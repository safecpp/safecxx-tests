/* A symbol table for a tiny configuration language, written with the C
   idioms that have no one-line translation to safe code. Each is numbered
   where it appears; ../README.md says what became of it. Input such as
       width=42;ratio=2.5;title='hello';dims=[3,4,5]
   defines symbols whose values are integers, reals, text or lists.
   Stage 0 of the hard C migration fixture. */
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* [1] An intrusive doubly linked list: the links live inside the element,
   and the element is recovered from a link by subtracting an offset. An
   empty list points at itself. */
struct list_head {
  struct list_head *next, *prev;
};

#define container_of(ptr, type, member) \
  ((type *)((char *)(ptr) - offsetof(type, member)))

static void list_init(struct list_head *h) { h->next = h->prev = h; }

static void list_add_tail(struct list_head *n, struct list_head *h) {
  n->prev = h->prev;
  n->next = h;
  h->prev->next = n;
  h->prev = n;
}

static void list_del(struct list_head *n) {
  n->prev->next = n->next;
  n->next->prev = n->prev;
  n->next = n->prev = NULL;
}

/* [2] A bump arena: allocations are never freed one by one, and all of them
   become invalid together when the arena is reset. Nothing in the types
   says which pointers came from it. */
struct arena {
  char *base;
  size_t used, cap;
};

static char *arena_copy(struct arena *a, const char *p, size_t n) {
  if (a->used + n + 1 > a->cap)
    return NULL;
  char *out = a->base + a->used;
  memcpy(out, p, n);
  out[n] = '\0';
  a->used += n + 1;
  return out;
}

static void arena_reset(struct arena *a) { a->used = 0; }

/* [3] A tagged union with [4] a hand-kept reference count and an ownership
   flag packed into bit-fields. Reading the member that the tag doesn't name
   is undefined; so is freeing text that isn't owned. */
enum kind { K_INT, K_REAL, K_TEXT, K_LIST, K_COUNT };

struct value {
  enum kind kind;
  unsigned refs : 24;
  unsigned owned : 1; /* K_TEXT: u.text was malloc'd and is freed with the value */
  union {
    long i;
    double r;
    char *text;
    struct {
      struct value **items; /* each item holds one reference */
      size_t n;
    } list;
  } u;
};

/* [5] A struct that ends in a flexible array member, is a node of the
   intrusive list, and points at another node of the same list. */
struct symbol {
  struct list_head link;
  struct symbol *parent; /* the symbol defined just before, or NULL */
  struct value *val;     /* holds one reference */
  size_t name_len;
  char name[];
};

/* [6] Global mutable state and an errno-style "last error". */
static struct list_head symbols;
static size_t symbol_count;
static int last_error;
static struct arena scratch;

/* [7] A callback kept for later, with an untyped context. */
static void (*on_define)(const struct symbol *, void *);
static void *on_define_ctx;

static struct value *value_new(enum kind k) {
  struct value *v = (struct value *)calloc(1, sizeof *v);
  if (!v)
    return NULL;
  v->kind = k;
  v->refs = 1;
  return v;
}

static struct value *value_ref(struct value *v) {
  v->refs++;
  return v;
}

static void value_unref(struct value *v) {
  if (!v || --v->refs != 0)
    return;
  if (v->kind == K_TEXT && v->owned)
    free(v->u.text);
  if (v->kind == K_LIST) {
    for (size_t i = 0; i < v->u.list.n; i++)
      value_unref(v->u.list.items[i]);
    free(v->u.list.items);
  }
  free(v);
}

/* [8] A variadic constructor: the count must match the arguments, and
   nothing checks that it does. Takes over one reference to each item. */
static struct value *value_list(size_t n, ...) {
  struct value *v = value_new(K_LIST);
  if (!v)
    return NULL;
  v->u.list.items = (struct value **)calloc(n ? n : 1, sizeof(struct value *));
  if (!v->u.list.items) {
    free(v);
    return NULL;
  }
  va_list ap;
  va_start(ap, n);
  for (size_t i = 0; i < n; i++)
    v->u.list.items[i] = va_arg(ap, struct value *);
  va_end(ap);
  v->u.list.n = n;
  return v;
}

/* [9] A table of function pointers indexed by the tag, written with
   designated initializers in an order that is not the enum's. */
struct kind_ops {
  const char *name;
  void (*print)(const struct value *, FILE *);
  long (*weight)(const struct value *);
};

extern const struct kind_ops ops[K_COUNT];

static void print_int(const struct value *v, FILE *f) { fprintf(f, "%ld", v->u.i); }
static void print_real(const struct value *v, FILE *f) { fprintf(f, "%g", v->u.r); }
static void print_text(const struct value *v, FILE *f) { fprintf(f, "'%s'", v->u.text); }
static void print_list(const struct value *v, FILE *f) {
  fputc('[', f);
  for (size_t i = 0; i < v->u.list.n; i++) {
    if (i)
      fputc(',', f);
    ops[v->u.list.items[i]->kind].print(v->u.list.items[i], f);
  }
  fputc(']', f);
}

static long weight_one(const struct value *v) { (void)v; return 1; }
static long weight_text(const struct value *v) { return (long)strlen(v->u.text); }
static long weight_list(const struct value *v) {
  long total = 0;
  for (size_t i = 0; i < v->u.list.n; i++)
    total += ops[v->u.list.items[i]->kind].weight(v->u.list.items[i]);
  return total;
}

const struct kind_ops ops[K_COUNT] = {
  [K_TEXT] = {"text", print_text, weight_text},
  [K_LIST] = {"list", print_list, weight_list},
  [K_INT] = {"int", print_int, weight_one},
  [K_REAL] = {"real", print_real, weight_one},
};

/* [10] Type punning through a union: the bits of a double. */
static uint64_t real_bits(double d) {
  union { double d; uint64_t u; } pun;
  pun.d = d;
  return pun.u;
}

/* [11] goto-based cleanup: each failure jumps to the label that undoes what
   has been done so far. Takes over the caller's reference to val, also on
   failure. Returns 0 or -1 with last_error set. */
static int define(const char *name, size_t name_len, struct value *val) {
  struct symbol *sym;
  char *check;

  if (name_len == 0) {
    last_error = EINVAL;
    goto fail_value;
  }
  sym = (struct symbol *)malloc(sizeof *sym + name_len + 1);
  if (!sym) {
    last_error = ENOMEM;
    goto fail_value;
  }
  memcpy(sym->name, name, name_len);
  sym->name[name_len] = '\0';
  sym->name_len = name_len;

  /* Names are letters, digits and '_'. */
  for (check = sym->name; *check; check++) {
    if (!(*check == '_' || (*check >= '0' && *check <= '9') ||
          ((*check | 32) >= 'a' && (*check | 32) <= 'z'))) {
      last_error = EILSEQ;
      goto fail_symbol;
    }
  }

  sym->val = val;
  sym->parent = symbols.prev == &symbols
                    ? NULL
                    : container_of(symbols.prev, struct symbol, link);
  list_add_tail(&sym->link, &symbols);
  symbol_count++;
  if (on_define)
    on_define(sym, on_define_ctx);
  return 0;

fail_symbol:
  free(sym);
fail_value:
  value_unref(val);
  return -1;
}

static struct symbol *find(const char *name) {
  for (struct list_head *p = symbols.next; p != &symbols; p = p->next) {
    struct symbol *s = container_of(p, struct symbol, link);
    if (strcmp(s->name, name) == 0)
      return s;
  }
  return NULL;
}

static void undefine(struct symbol *s) {
  /* Whoever pointed at s as its parent now points at s's parent. */
  for (struct list_head *p = symbols.next; p != &symbols; p = p->next) {
    struct symbol *t = container_of(p, struct symbol, link);
    if (t->parent == s)
      t->parent = s->parent;
  }
  list_del(&s->link);
  value_unref(s->val);
  free(s);
  symbol_count--;
}

/* [12] An out-parameter that hands ownership to the caller: on success *out
   is a malloc'd copy the caller must free. */
static int lookup_text(const char *name, char **out) {
  struct symbol *s = find(name);
  if (!s || s->val->kind != K_TEXT) {
    last_error = ENOENT;
    return -1;
  }
  size_t n = strlen(s->val->u.text);
  *out = (char *)malloc(n + 1);
  if (!*out) {
    last_error = ENOMEM;
    return -1;
  }
  memcpy(*out, s->val->u.text, n + 1);
  return 0;
}

/* [13] Parsing by pointer arithmetic: a cursor and an end pointer, walked
   forwards and backwards. */
static const char *skip_space(const char *p, const char *end) {
  while (p < end && (*p == ' ' || *p == '\t'))
    p++;
  return p;
}

static struct value *parse_value(const char **cursor, const char *end) {
  const char *p = skip_space(*cursor, end);
  struct value *v = NULL;

  if (p < end && *p == '\'') {
    const char *close = (const char *)memchr(p + 1, '\'', (size_t)(end - p - 1));
    if (!close)
      return NULL;
    v = value_new(K_TEXT);
    if (!v)
      return NULL;
    size_t n = (size_t)(close - p - 1);
    v->u.text = (char *)malloc(n + 1);
    if (!v->u.text) {
      free(v);
      return NULL;
    }
    memcpy(v->u.text, p + 1, n);
    v->u.text[n] = '\0';
    v->owned = 1;
    p = close + 1;
  } else if (p < end && *p == '[') {
    v = value_list(0);
    if (!v)
      return NULL;
    p++;
    while ((p = skip_space(p, end)) < end && *p != ']') {
      struct value *item = parse_value(&p, end);
      if (!item) {
        value_unref(v);
        return NULL;
      }
      struct value **items = (struct value **)
          realloc(v->u.list.items, (v->u.list.n + 1) * sizeof *items);
      if (!items) {
        value_unref(item);
        value_unref(v);
        return NULL;
      }
      items[v->u.list.n++] = item;
      v->u.list.items = items;
      p = skip_space(p, end);
      if (p < end && *p == ',')
        p++;
    }
    if (p == end) {
      value_unref(v);
      return NULL;
    }
    p++;
  } else {
    char *stop;
    char number[32];
    size_t n = 0;
    while (p + n < end && n < sizeof number - 1 && p[n] != ';' && p[n] != ',' &&
           p[n] != ']' && p[n] != ' ')
      n++;
    if (n == 0)
      return NULL;
    memcpy(number, p, n);
    number[n] = '\0';
    if (memchr(number, '.', n)) {
      v = value_new(K_REAL);
      if (v)
        v->u.r = strtod(number, &stop);
    } else {
      v = value_new(K_INT);
      if (v)
        v->u.i = strtol(number, &stop, 10);
    }
    if (!v)
      return NULL;
    if (*stop != '\0') {
      value_unref(v);
      return NULL;
    }
    p += n;
  }
  *cursor = p;
  return v;
}

/* Defines every "name=value" in the text, separated by ';'. Returns how many
   were defined, or -1 at the first error. */
static int parse(const char *text) {
  const char *p = text, *end = text + strlen(text);
  int count = 0;
  while ((p = skip_space(p, end)) < end) {
    const char *eq = (const char *)memchr(p, '=', (size_t)(end - p));
    if (!eq) {
      last_error = EINVAL;
      return -1;
    }
    /* Trim the name by walking back from the '='. */
    const char *name_end = eq;
    while (name_end > p && name_end[-1] == ' ')
      name_end--;
    /* The name is copied into the arena: it is needed only until define. */
    char *name = arena_copy(&scratch, p, (size_t)(name_end - p));
    if (!name) {
      last_error = ENOMEM;
      return -1;
    }
    p = eq + 1;
    struct value *v = parse_value(&p, end);
    if (!v) {
      last_error = EINVAL;
      return -1;
    }
    if (define(name, strlen(name), v) != 0)
      return -1;
    count++;
    p = skip_space(p, end);
    if (p < end && *p == ';')
      p++;
  }
  arena_reset(&scratch);
  return count;
}

static int by_name(const void *a, const void *b) {
  const struct symbol *x = *(const struct symbol *const *)a;
  const struct symbol *y = *(const struct symbol *const *)b;
  return strcmp(x->name, y->name);
}

/* [14] A variable-length array of pointers into the list, sorted with qsort. */
static void print_sorted(FILE *f) {
  struct symbol *sorted[symbol_count ? symbol_count : 1];
  size_t n = 0;
  for (struct list_head *p = symbols.next; p != &symbols; p = p->next)
    sorted[n++] = container_of(p, struct symbol, link);
  qsort(sorted, n, sizeof sorted[0], by_name);
  for (size_t i = 0; i < n; i++) {
    const struct symbol *s = sorted[i];
    fprintf(f, "%s (%s, weight %ld, after %s) = ", s->name, ops[s->val->kind].name,
            ops[s->val->kind].weight(s->val), s->parent ? s->parent->name : "-");
    ops[s->val->kind].print(s->val, f);
    fputc('\n', f);
  }
}

static void count_defines(const struct symbol *s, void *ctx) {
  (void)s;
  ++*(int *)ctx;
}

/* [15] Editing a buffer in place with overlapping moves: removes every
   occurrence of c from the NUL-terminated text. */
static void strip_char(char *text, char c) {
  char *hit;
  while ((hit = strchr(text, c)) != NULL)
    memmove(hit, hit + 1, strlen(hit + 1) + 1);
}

static void teardown(void) {
  while (symbols.next != &symbols)
    undefine(container_of(symbols.next, struct symbol, link));
  free(scratch.base);
}

int main(int argc, char **argv) {
  const char *bug = argc > 1 ? argv[1] : "";
  int defined = 0;

  list_init(&symbols);
  scratch.cap = 256;
  scratch.base = (char *)malloc(scratch.cap);
  if (!scratch.base)
    return 1;
  on_define = count_defines;
  on_define_ctx = &defined;

  int n = parse("width=42; ratio = 2.5;title='hello world';dims=[3,4,5];nested=[1,['a','bc'],2.5]");
  printf("parsed %d, hook saw %d, error %d\n", n, defined, last_error);
  print_sorted(stdout);

  /* One value shared by two symbols through the reference count. */
  struct symbol *dims = find("dims");
  define("alias", 5, value_ref(dims->val));
  printf("dims refs %u\n", (unsigned)dims->val->refs);
  undefine(find("dims"));
  printf("alias refs %u, after %s\n", (unsigned)find("alias")->val->refs,
         find("alias")->parent->name);

  char *copy = NULL;
  if (lookup_text("title", &copy) == 0) {
    strip_char(copy, 'l');
    printf("title without l: %s\n", copy);
    free(copy);
  }
  printf("lookup of an int: %d, error %s\n", lookup_text("width", &copy),
         last_error == ENOENT ? "ENOENT" : "other");

  printf("bad name: %d, error %s\n", parse("bad name=1"),
         last_error == EILSEQ ? "EILSEQ" : "other");
  printf("bits of 2.5: %016llx\n", (unsigned long long)real_bits(2.5));

  struct value *three = value_new(K_INT);
  three->u.i = 3;
  struct value *made = value_list(2, three, value_ref(three));
  printf("list of one shared int: weight %ld, refs %u\n",
         ops[K_LIST].weight(made), (unsigned)three->refs);
  value_unref(made);
  printf("symbols %zu\n", symbol_count);

  /* The bugs these idioms invite. Each is undefined behaviour in C. */
  if (strcmp(bug, "iterate-delete") == 0) {
    /* [1] Removing while walking: p->next is read from a freed node. */
    for (struct list_head *p = symbols.next; p != &symbols; p = p->next)
      undefine(container_of(p, struct symbol, link));
  } else if (strcmp(bug, "wrong-member") == 0) {
    /* [3] The tag says int; the text member is read. */
    printf("%s\n", find("width")->val->u.text);
  } else if (strcmp(bug, "double-unref") == 0) {
    /* [4] One reference, dropped twice. */
    struct value *v = value_new(K_INT);
    value_unref(v);
    value_unref(v);
  } else if (strcmp(bug, "not-owned") == 0) {
    /* [4] Text that points at a literal, marked as owned. */
    struct value *v = value_new(K_TEXT);
    v->u.text = (char *)"literal";
    v->owned = 1;
    value_unref(v);
  } else if (strcmp(bug, "stale-arena") == 0) {
    /* [2] A name kept from the arena across a reset: it now reads
       whatever was copied there next. */
    arena_reset(&scratch);
    char *kept = arena_copy(&scratch, "first", 5);
    arena_reset(&scratch);
    arena_copy(&scratch, "OTHER", 5);
    printf("kept %s\n", kept);
  } else if (strcmp(bug, "use-after-undefine") == 0) {
    /* [5] A pointer to a symbol outlives the symbol. */
    struct symbol *w = find("width");
    undefine(w);
    printf("%s\n", w->name);
  } else if (strcmp(bug, "short-list") == 0) {
    /* [8] The count says three, two are passed. */
    struct value *v = value_list(3, value_new(K_INT), value_new(K_INT));
    value_unref(v);
  }

  teardown();
  return 0;
}

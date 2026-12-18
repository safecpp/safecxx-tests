/* A growable buffer of ints, written the way C usually is: an owning pointer
   with a separate length, a pointer-and-length parameter, a pointer into the
   buffer returned to the caller, an out-parameter, and a callback with a
   void* context. Stage 0 of the C migration fixture; see ../README.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum order { ASCENDING, DESCENDING };

struct intbuf {
  int *data;    /* owns len initialized ints, room for cap */
  size_t len;
  size_t cap;
};

/* Returns a new empty buffer that the caller frees with intbuf_free, or NULL. */
struct intbuf *intbuf_new(void) {
  struct intbuf *new_buf = (struct intbuf *)malloc(sizeof(struct intbuf));
  if (!new_buf)
    return NULL;
  new_buf->data = NULL;
  new_buf->len = 0;
  new_buf->cap = 0;
  return new_buf;
}

void intbuf_free(struct intbuf *b) {
  if (!b)
    return;
  free(b->data);
  free(b);
}

/* Appends v. Returns 0, or -1 when memory runs out. May move the ints. */
int intbuf_push(struct intbuf *b, int v) {
  if (b->len == b->cap) {
    size_t cap = b->cap ? b->cap * 2 : 4;
    int *data = (int *)realloc(b->data, cap * sizeof(int));
    if (!data)
      return -1;
    b->data = data;
    b->cap = cap;
  }
  b->data[b->len++] = v;
  return 0;
}

/* The sum of the n ints at p. */
long sum(const int *p, size_t n) {
  long total = 0;
  for (size_t i = 0; i < n; i++)
    total += p[i];
  return total;
}

/* A pointer to the largest int in the buffer, or NULL if it is empty. The
   pointer is valid until the next intbuf_push. */
int *intbuf_max(struct intbuf *b) {
  int *best = NULL;
  for (size_t i = 0; i < b->len; i++)
    if (!best || b->data[i] > *best)
      best = &b->data[i];
  return best;
}

/* Stores the smallest and largest ints through the out-parameters. Returns 0
   if the buffer is empty and leaves them alone. */
int intbuf_range(const struct intbuf *b, int *lo, int *hi) {
  if (b->len == 0)
    return 0;
  *lo = *hi = b->data[0];
  for (size_t i = 1; i < b->len; i++) {
    if (b->data[i] < *lo) *lo = b->data[i];
    if (b->data[i] > *hi) *hi = b->data[i];
  }
  return 1;
}

/* Calls fn(value, ctx) for each int in order. */
void intbuf_each(const struct intbuf *b, void (*fn)(int, void *), void *ctx) {
  for (size_t i = 0; i < b->len; i++)
    fn(b->data[i], ctx);
}

static int compare_ascending(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  return (x > y) - (x < y);
}

static int compare_descending(const void *a, const void *b) {
  return compare_ascending(b, a);
}

void intbuf_sort(struct intbuf *b, enum order o) {
  qsort(b->data, b->len, sizeof(int),
        o == ASCENDING ? compare_ascending : compare_descending);
}

static void count_even(int v, void *ctx) {
  int *count = (int *)ctx;
  if (v % 2 == 0)
    ++*count;
}

int main(int argc, char **argv) {
  struct intbuf *b = intbuf_new();
  if (!b)
    return 1;
  int values[] = {5, 3, 9, 1, 7, 4};
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++)
    if (intbuf_push(b, values[i]) != 0)
      return 1;

  printf("sum %ld\n", sum(b->data, b->len));

  int *max = intbuf_max(b);
  printf("max %d\n", max ? *max : -1);

  int lo = 0, hi = 0;
  if (intbuf_range(b, &lo, &hi))
    printf("range %d %d\n", lo, hi);

  int even = 0;
  intbuf_each(b, count_even, &even);
  printf("even %d\n", even);

  enum order o = (enum order)1;
  intbuf_sort(b, o);
  printf("sorted");
  for (size_t i = 0; i < b->len; i++)
    printf(" %d", b->data[i]);
  printf("\n");

  /* The two bugs this code invites. Each is undefined behaviour in C. */
  if (argc > 1 && strcmp(argv[1], "dangling") == 0) {
    int *first = intbuf_max(b);
    for (int i = 0; i < 100; i++)
      intbuf_push(b, i);            /* moves the ints: first now dangles */
    printf("dangling %d\n", *first);
  }
  if (argc > 1 && strcmp(argv[1], "overflow") == 0)
    printf("overflow %ld\n", sum(b->data, b->len + 1000));  /* reads past the end */

  intbuf_free(b);
  return 0;
}

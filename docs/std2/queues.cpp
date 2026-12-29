// The examples of spec/std2-guide/queues.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: stack
void make_stack() safe {
  stack<int> s;
  mut s.push(1);
  stack<int> copy = cpy s;
  mut copy.push(2);
  assert(s.size() == 1 && copy.size() == 2);
}

// example: stack::size
void stack_size() safe {
  stack<int> s;
  mut s.push(1);
  mut s.push(2);
  assert(s.size() == 2);
}

// example: stack::empty
void stack_empty() safe {
  stack<int> s;
  assert(s.empty());
  mut s.push(1);
  assert(!s.empty());
}

// example: stack::top
void stack_top() safe {
  stack<int> s;
  mut s.push(1);
  mut s.push(2);
  assert(*s.top() == 2);
  *mut s.top() = 20;
  assert(*s.top() == 20 && s.size() == 2);
}

// example: stack::peek
void stack_peek() safe {
  stack<int> s;
  assert(s.peek().is_none());
  mut s.push(1);
  mut s.push(2);
  assert(*s.peek().or_panic() == 2);
  *(mut s.peek_mut()).or_panic() = 20;
  assert(*s.top() == 20 && s.size() == 2);
}

// example: stack::push
void stack_push() safe {
  stack<string> s;
  mut s.push(string("first"));
  mut s.push(string("second"));
  assert(*s.top() == "second");
}

// example: stack::pop
void stack_pop() safe {
  stack<int> s;
  mut s.push(1);
  mut s.push(2);
  assert(mut s.pop() == optional<int>(.some(2)));
  assert(mut s.pop() == optional<int>(.some(1)));
  assert((mut s.pop()).is_none());
}

// example: stack::clear
void stack_clear() safe {
  stack<int> s;
  mut s.push(1);
  mut s.push(2);
  mut s.clear();
  assert(s.empty());
}

// example: queue
void make_queue() safe {
  queue<int> q;
  mut q.push(1);
  queue<int> copy = cpy q;
  mut copy.push(2);
  assert(q.size() == 1 && copy.size() == 2);
}

// example: queue::size
void queue_size() safe {
  queue<int> q;
  mut q.push(1);
  mut q.push(2);
  assert(q.size() == 2);
}

// example: queue::empty
void queue_empty() safe {
  queue<int> q;
  assert(q.empty());
  mut q.push(1);
  assert(!q.empty());
}

// example: queue::front
void queue_front() safe {
  queue<int> q;
  mut q.push(1);
  mut q.push(2);
  assert(*q.front() == 1);
  assert(q.size() == 2);  // still there
}

// example: queue::back
void queue_back() safe {
  queue<int> q;
  mut q.push(1);
  mut q.push(2);
  assert(*q.back() == 2);
}

// example: queue::peek
void queue_peek() safe {
  queue<int> q;
  assert(q.peek().is_none() && q.peek_back().is_none());
  mut q.push(1);
  mut q.push(2);
  assert(*q.peek().or_panic() == 1);
  assert(*q.peek_back().or_panic() == 2);
  assert(q.size() == 2);  // still there
}

// example: queue::push
void queue_push() safe {
  queue<string> q;
  mut q.push(string("first"));
  mut q.push(string("second"));
  assert(*q.front() == "first" && *q.back() == "second");
}

// example: queue::pop
void queue_pop() safe {
  queue<int> q;
  mut q.push(1);
  mut q.push(2);
  assert(mut q.pop() == optional<int>(.some(1)));
  assert(mut q.pop() == optional<int>(.some(2)));
  assert((mut q.pop()).is_none());
}

// example: queue::clear
void queue_clear() safe {
  queue<int> q;
  mut q.push(1);
  mut q.clear();
  assert(q.empty());
}

// example: priority_queue
void make_priority_queue() safe {
  priority_queue<int> q;
  mut q.push(3);
  mut q.push(5);
  mut q.push(1);
  assert(*q.top() == 5);
}

// example: priority_queue order setup
struct nearest {
  int centre;

  int distance(const self^, int x) safe {
    return x < self->centre ? self->centre - x : x - self->centre;
  }
  // Whether a is further from the centre than b, and so leaves after it.
  bool operator()(const self^, const int^ a, const int^ b) safe {
    return self.distance(*a) > self.distance(*b);
  }
};

// example: priority_queue order
void ordered_priority_queue() safe {
  priority_queue<int, nearest> q(nearest{10});
  mut q.push(30);
  mut q.push(9);
  mut q.push(14);
  assert(*q.top() == 9);
}

// example: priority_queue::size
void priority_queue_size() safe {
  priority_queue<int> q;
  mut q.push(1);
  mut q.push(1);
  assert(q.size() == 2);
}

// example: priority_queue::empty
void priority_queue_empty() safe {
  priority_queue<int> q;
  assert(q.empty());
  mut q.push(1);
  assert(!q.empty());
}

// example: priority_queue::top
void priority_queue_top() safe {
  priority_queue<string> q;
  mut q.push(string("fig"));
  mut q.push(string("pear"));
  mut q.push(string("apple"));
  assert(*q.top() == "pear");
  assert(q.size() == 3);  // still there
}

// example: try_push
void try_push() safe {
  stack<string> s;
  match (mut s.try_push(string("a"))) {
    .ok(_)     => assert(s.size() == 1);
    .err(back) => assert(back == "a" && s.empty());  // no memory
  };
  priority_queue<int> h;
  assert((mut h.try_push(3)).is_ok() && (mut h.try_push(8)).is_ok());
  assert(*h.top() == 8);
  queue<int> q;
  assert((mut q.try_push(1)).is_ok());
  assert(q.try_clone().or_panic().size() == 1);
}

// example: priority_queue::peek
void priority_queue_peek() safe {
  priority_queue<int> q;
  assert(q.peek().is_none());
  mut q.push(3);
  mut q.push(8);
  assert(*q.peek().or_panic() == 8);
}

// example: priority_queue::push
void priority_queue_push() safe {
  priority_queue<int> q;
  mut q.push(2);
  assert(*q.top() == 2);
  mut q.push(7);
  assert(*q.top() == 7);
  mut q.push(4);
  assert(*q.top() == 7);
}

// example: priority_queue::pop
void priority_queue_pop() safe {
  priority_queue<int> q;
  mut q.push(2);
  mut q.push(7);
  mut q.push(4);
  assert(mut q.pop() == optional<int>(.some(7)));
  assert(mut q.pop() == optional<int>(.some(4)));
  assert(mut q.pop() == optional<int>(.some(2)));
  assert((mut q.pop()).is_none());
}

// example: priority_queue::clear
void priority_queue_clear() safe {
  priority_queue<int> q;
  mut q.push(1);
  mut q.clear();
  assert(q.empty());
}

// example: binary_heap
void heap() safe {
  binary_heap<int> h;
  mut h.push(1);
  mut h.push(2);
  assert(mut h.pop() == optional<int>(.some(2)));
}
// end

int main() {
  make_stack(); stack_size(); stack_empty(); stack_top(); stack_push(); stack_pop();
  stack_clear(); make_queue(); queue_size(); queue_empty(); queue_front();
  queue_back(); queue_push(); queue_pop(); queue_clear(); make_priority_queue();
  ordered_priority_queue(); priority_queue_size(); priority_queue_empty();
  priority_queue_top(); priority_queue_push(); priority_queue_pop();
  priority_queue_clear(); heap(); stack_peek(); queue_peek();
  priority_queue_peek(); try_push();
}

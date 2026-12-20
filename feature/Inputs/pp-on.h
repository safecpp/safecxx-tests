#feature on safety
// Turns safety on and leaves it on at its end. OnClass is not trivially
// copyable, so relocating it is allowed only because it is defined with
// safety on.
struct OnClass {
  int *p;
  OnClass();
  OnClass(OnClass &&) noexcept;
  ~OnClass();
};

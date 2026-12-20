// No #feature: safety is off here whatever the including file says, so
// Legacy is a legacy class that 'rel' refuses.
struct Legacy {
  int *p;
  Legacy();
  Legacy(Legacy &&) noexcept;
  ~Legacy();
};

module;
#feature on safety
export module b;

export (int, double) make_pair_b(int i, double d) safe { return (i, d); }

export [int; 2] make_array_b() safe { return [int; 2] {3, 4}; }

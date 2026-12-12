// Freestanding input: no headers, external calls, relocations or literal pools.
int arithmetic(int a, int b) { return (a + b) * 3; }

int memory(int *p, int value) {
  p[1] = value;
  return p[0] + value;
}

int branch(int n) {
  int sum = 0;
  while (n > 0) {
    sum += n;
    // Keep a real loop at optimization levels that otherwise find a closed
    // form.
    __asm__ volatile("" : "+r"(n));
    --n;
  }
  return sum;
}

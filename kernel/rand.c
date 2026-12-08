#include "types.h"
#include "riscv.h"
#include "defs.h"

int
rand(void)
{
  return (int)(random_u64() & 0x7fffffff);
}

void
srand(unsigned int seed)
{
  (void)seed;
}
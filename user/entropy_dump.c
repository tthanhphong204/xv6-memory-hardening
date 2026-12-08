#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int stack_var = 0;
  void *heap_var = malloc(16);
  void *mmap_addr = mmap(4096);
  if (heap_var == 0 || (uint64)mmap_addr == (uint64)-1) {
    printf("entropy_dump: malloc failed\n");
    exit(1);
  }
  *(volatile char *)mmap_addr = 1;
  printf("ENTROPY_DUMP: stack_addr=%p heap_addr=%p mmap_addr=%p\n",
         (void *)&stack_var, heap_var, mmap_addr);
  free(heap_var);
  exit(0);
}
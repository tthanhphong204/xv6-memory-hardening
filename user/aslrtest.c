#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
  int local_var = 42;
  void *heap_var = malloc(16);
  volatile int *map = mmap(4096);
  if (heap_var == 0 || (uint64)map == (uint64)-1) {
    printf("aslrtest: malloc failed\n");
    exit(1);
  }
  *map = local_var;
  int pid = fork();
  if (pid < 0) {
    printf("aslrtest: fork failed\n");
    exit(1);
  }
  if (pid == 0) {
    if (*map != local_var)
      exit(1);
    *map = 0;
    exit(0);
  }
  int status;
  if (wait(&status) != pid || status != 0 || *map != local_var) {
    printf("aslrtest: mmap fork copy failed\n");
    exit(1);
  }
  printf("ASLR stack=%p heap=%p mmap=%p\n", (void *)&local_var, heap_var,
         (void *)map);
  free(heap_var);
  exit(0);
}
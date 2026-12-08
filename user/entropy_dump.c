#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
  int local_var = 0;
  void *heap_var = malloc(16);
  void *mmap_addr = mmap(4096);
  if (heap_var == 0 || mmap_addr == (void *)-1) {
    printf("Lỗi: không cấp phát được vùng nhớ.\n");
    exit(1);
  }

  printf("Địa chỉ Stack: %p\n", (void *)&local_var);
  printf("Địa chỉ Heap: %p\n", heap_var);
  printf("Địa chỉ mmap: %p\n", mmap_addr);
  free(heap_var);
  exit(0);
}
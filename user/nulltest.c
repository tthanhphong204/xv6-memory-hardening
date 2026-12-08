#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
  int pid = fork();
  int status;
  if (pid < 0) {
    printf("Lỗi: không tạo được tiến trình kiểm thử.\n");
    exit(1);
  }

  if (pid == 0) {
    volatile int *null_ptr = (int *)0;
    int value = *null_ptr;

    printf("Exploit thành công: đọc được địa chỉ NULL, giá trị = %d\n", value);
    exit(0);
  }

  if (wait(&status) != pid) {
    printf("Lỗi: không thu được kết quả kiểm thử.\n");
    exit(1);
  }
  if (status == 0)
    printf("Kết quả: exploit NULL thành công trên kernel không hardening.\n");
  else
    printf("Kết quả: kernel hardened đã chặn truy cập NULL.\n");
  exit(0);
}
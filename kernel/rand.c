#include "types.h"
<<<<<<< HEAD

// Biến lưu trạng thái tiếp theo của bộ sinh số ngẫu nhiên
static unsigned long rand_next = 123456789;

// Hàm sinh số ngẫu nhiên (trả về một số nguyên)
int
rand(void)
{
  rand_next = rand_next * 1103515245 + 12345;
  return (unsigned int)(rand_next / 65536) % 32768;
}

// Hàm khởi tạo hạt giống (seed) để thay đổi chuỗi ngẫu nhiên khi cần
void
srand(unsigned int seed)
{
  rand_next = seed;
=======
#include "param.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

static uint64 prng_state = 0x123456789ABCDEF0;

void randinit(void) {
    prng_state ^= r_time();
    if (prng_state == 0)
        prng_state = 0x123456789ABCDEF0;
}

unsigned long long rand(void) {
    prng_state ^= r_time();
    if (prng_state == 0)
        prng_state = 0x123456789ABCDEF0;

    prng_state ^= prng_state << 13;
    prng_state ^= prng_state >> 7;
    prng_state ^= prng_state << 17;
    return prng_state;
>>>>>>> hungdev
}
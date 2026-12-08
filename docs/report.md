# Báo cáo đồ án: Memory Protection Hardening cho xv6

## 1. Mục tiêu

Bổ sung bốn cơ chế bảo vệ bộ nhớ cho xv6 RISC-V: chặn truy cập user vào trang 0, ASLR cho stack/heap/mmap base, nguồn pseudo-random trong kernel và stack canary cho user process.

Kết quả cần đạt:

- Mỗi tiến trình có một giá trị canary riêng.
- User không thể truy cập địa chỉ ảo 0.
- Vị trí stack, heap và mmap base thay đổi theo process.
- Có thể ghi lại và phân tích 1000 mẫu địa chỉ.
- Canary được khởi tạo trước khi user program chạy.
- Protected function lưu và kiểm tra canary thực sự trước khi trả về.
- Negative test ghi vượt vùng buffer phải kích hoạt cơ chế phát hiện.
- Kernel và userland build thành công.
- Có tài liệu kiến trúc, build và kiểm thử.

## 2. Thiết kế

### 2.1 Canary theo tiến trình

`struct proc` trong `kernel/proc.h` lưu canary 64-bit bằng:

```c
uint64 stack_canary;
```

Trong `allocproc()` (`kernel/proc.c`), canary được sinh bằng `random_u64()` và gán cho process mới:

```c
p->stack_canary = random_u64();
```

Giá trị có được đặt lại `0` trong `freeproc()` để tránh để dữ liệu canary sống sót sau khi process slot được tái sử dụng. Khi `fork()` sao chép user address space, child kế thừa canary của parent để guard trong memory khớp với guard của compiler và các stack frame đang chạy. Khi `exec()` thay image, kernel sinh canary mới; `start()` lấy giá trị đó trước khi gọi `main()`.

Lưu ý: `fork()` giữ guard vì child kế thừa các stack frame và user memory của parent; mỗi image mới nhận guard khi `exec()`. Implementation `random_u64()` hiện là pseudo-random dựa trên timer, địa chỉ và xorshift, chưa phải entropy cryptographic.

### 2.2 Truyền canary sang user space

System call `getcanary` được:

- khai báo trong `kernel/syscall.h`;
- đăng ký trong syscall dispatch table;
- implement trong `kernel/sysproc.c`;
- khai báo cho user chương trình trong `user/user.h`.

Khi tiến trình bắt đầu bằng `start()` trong `user/ulib.c`, kernel canary được lấy một lần:

```c
__stack_chk_guard = getcanary();
```

Giá trị này trở thành `__stack_chk_guard` chung của user process.

### 2.3 Instrument của compiler

`Makefile` dùng `-fstack-protector-strong` cho mọi user program:

```make
USER_CFLAGS = $(filter-out -fno-stack-protector,$(CFLAGS)) \
              -fstack-protector-strong
```

Với hàm có local array hoặc cấu trúc nguy cơ, GCC:

1. load `__stack_chk_guard`;
2. lưu guard vào stack frame;
3. thực hiện nội dung hàm;
4. so sánh guard trên stack với `__stack_chk_guard`;
5. gọi `__stack_chk_fail()` nếu guard đã thay đổi.

Kết quả assembly cho `overflow_test` có thể kiểm tra bằng:

```sh
riscv64-unknown-elf-objdump -d user/_overflow
```

Assembly đã chứng minh epilogue chứa load guard, XOR/so sánh và nhánh tới `__stack_chk_fail`.

### 2.4 Xử lý khi mismatch

Trong `user/ulib.c`:

```c
__attribute__((no_stack_protector))
void __stack_chk_fail(void)
{
  write(1, "STACK CANARY MISMATCH\n", 22);
  exit(1);
}
```

Như vậy, một mismatch kết thúc tiến trình thay vì cho phép hàm trả về với return address/stack frame đã bị chỉnh sửa.

### 2.5 Trang 0 và ASLR

`exec()` xóa quyền user (`PTE_U`) khỏi PTE của trang 0 sau khi nạp ELF. User dereference NULL vì vậy gây page fault. `random_u64()` là nguồn pseudo-random dùng chung; `exec()` chọn độ lệch stack, lần `sbrk()` đầu tiên chọn khoảng trống heap, còn `allocproc()` chọn mmap base. System call `mmap()` hiện trả về địa chỉ ngẫu nhiên và ghi nhận VMA, nhưng chưa cấp/map trang vật lý.

`scripts/measure_entropy.py` chạy `entropy_dump` 1000 lần, ghi địa chỉ Stack/Heap/mmap vào CSV; `scripts/analyze_entropy.py` báo số địa chỉ duy nhất và Shannon entropy từng vùng.

## 3. Chương trình kiểm thử

### 3.1 Test bình thường

`user/canary.c` chạy hàm `normal_test()` với local array cố định kích thước hợp lệ. Kết quả mong đợi:

```text
Normal test: buffer[0] = A
Normal function completed.
Stack canary normal test passed.
```

Test này xác nhận guard được khởi tạo và không phát cảnh báo sai trong stack hợp lệ.

### 3.2 Negative test buffer overflow

`user/exploit_overflow.c` khai báo buffer 16 byte và cố ghi ngoài vùng bằng pointer truy cập 80 byte:

```c
volatile char buffer[16];

smash_stack(buffer, 80);
```

Hàm ghi vượt buffer bằng các lần truy cập `volatile`, làm thay đổi canary được compiler đặt trong stack frame. Test chạy overflow trong child process; parent kiểm tra `getcanary()` khớp `__stack_chk_guard` trong child và xác nhận child thoát với status `1` do `__stack_chk_fail()`. Nếu protected function trả về bình thường, test thất bại.

Negative test được đặt tên user binary ngắn là `overflow` để không vượt giới hạn tên file trong xv6 filesystem:

```make
$U/_overflow
```

### 3.3 Đối chứng exploit NULL

`user/nulltest.c` dereference NULL trong tiến trình con. Trên xv6 gốc có trang 0 user-accessible, child hoàn tất và parent báo exploit thành công; trên kernel hardened, child bị page fault tại địa chỉ 0 và parent báo truy cập đã bị chặn. Trong lượt kiểm thử hiện tại, xác nhận runtime được thực hiện trên kernel hardened.

## 4. Kết quả kiểm thử

### 4.1 Build kernel

Kết quả build kernel thành công:

- `make -j4` tạo `kernel/kernel`.
- Không còn duplicate symbol `sys_getcanary` giữa `sysproc.c` và `syscall.c`.
- QEMU boot được với kernel và init shell.

### 4.2 Build userland và filesystem

`make fs.img` tạo thành công:

- `user/_canary`;
- `user/_overflow`;
- `fs.img`.

Đã sửa tên binary từ `_exploit_overflow` sang `_overflow` vì `DIRSIZ` giới hạn tên file xv6.

### 4.3 Runtime smoke test

Trong shell QEMU:

```text
$ canary
Normal test: buffer[0] = A
Normal function completed.
Stack canary normal test passed
```

Kết quả xác nhận canary không bị mismatch trong luồng bình thường.

### 4.4 Runtime overflow test

Trong shell QEMU:

```text
$ overflow
Attempting stack-smash overflow as a negative test.
Overflow test starting...
STACK CANARY MISMATCH
Stack overflow test passed.
```

Test ghi 80 byte qua buffer 16 byte trong child process. Parent xác nhận kernel canary của child khớp compiler guard được kế thừa khi `fork()`, rồi xác nhận child thoát với status `1` sau khi `__stack_chk_fail()` chạy.

### 4.5 Kiểm tra compiler instrumentation

Assembly của `overflow_test` xác nhận:

- local guard được lưu tại offset âm của frame;
- guard được load lại tại epilogue;
- guard được XOR/so sánh với giá trị global;
- `__stack_chk_fail` là nhánh sai.

### 4.6 Đo entropy ASLR

Chạy `scripts/measure_entropy.py` 1000 lần trong QEMU và phân tích bằng `scripts/analyze_entropy.py` cho kết quả:

| Vùng nhớ | Địa chỉ khác nhau | Entropy Shannon |
| --- | ---: | ---: |
| Stack | 128 | 6.89 bits |
| Heap | 178 | 7.21 bits |
| mmap | 621 | 9.11 bits |

Các mẫu xác nhận địa chỉ thay đổi giữa các lần chạy. Đây là entropy thực nghiệm của mẫu đo, không phải cam kết entropy mật mã.

## 5. Hạn chế

- Stack protector chỉ được bật cho user program, không phải kernel.
- `random_u64()` là pseudo-random khởi tạo từ timer và địa chỉ kernel, không phải nguồn entropy cryptographic.
- `mmap()` hiện chỉ chọn/ghi nhận vùng địa chỉ; chưa ánh xạ trang vật lý hoặc hỗ trợ file-backed mapping.
- PIE và ngẫu nhiên hóa địa chỉ code chưa được triển khai.
- Stack protector phát hiện stack corruption ở epilogue của hàm được compiler instrument; không ngăn mọi illegal memory access.
- GCC instrument phụ thuộc compiler flag và không bảo vệ mọi trường hợp bằng ngôn ngữ C.
- Chưa bổ sung NX và control-flow integrity.

## 6. Kết luận

Đồ án hợp nhất các thay đổi hardening vào xv6 hiện có: trang 0 không truy cập được từ user, ASLR được áp dụng cho stack/heap/mmap base, kernel cung cấp pseudo-random values, và GCC stack protector kiểm tra canary theo process trước khi protected function trả về.

Các thành phẩm chính:

- `kernel/proc.h`, `kernel/proc.c`: thiết kế canary theo process.
- `kernel/exec.c`, `kernel/sysproc.c`: unmapped page 0 và ASLR cho stack/heap/mmap.
- `kernel/random.c`: nguồn pseudo-random trong kernel.
- `kernel/sysproc.c`, `kernel/syscall.c`, `kernel/syscall.h`: system call canary.
- `user/ulib.c`: guard initialization và fail handler.
- `Makefile`: compiler instrumentation.
- `user/canary.c`: test bình thường.
- `user/exploit_overflow.c`: negative overflow test.
- `user/nullderef.c`, `user/entropy_dump.c`: kiểm tra NULL và thu thập địa chỉ.
- `scripts/measure_entropy.py`, `scripts/analyze_entropy.py`: đo 1000 mẫu và phân tích entropy.
- `README.md` và `docs/report.md`: tài liệu và báo cáo.
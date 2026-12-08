# xv6 Memory Hardening

Đồ án tăng cường bảo vệ bộ nhớ cho xv6 RISC-V bằng cách không cho user truy cập trang 0, ngẫu nhiên hóa vị trí stack/heap/mmap, cung cấp nguồn entropy trong kernel và dùng stack canary riêng cho từng tiến trình.

## Tính năng

- Canary riêng cho từng tiến trình.
- Sinh canary bằng `random_u64()` trong quá trình cấp process.
- Trang 0 không có quyền user, nên dereference con trỏ NULL gây page fault.
- ASLR cho stack, heap và địa chỉ trả về của `mmap`.
- Nguồn pseudo-random dùng chung trong kernel cho ASLR và canary.
- System call `getcanary` chuyển canary từ kernel sang user space.
- Khởi tạo `__stack_chk_guard` trong `start()`.
- GCC `-fstack-protector-strong` instrument các hàm user có nguy cơ overflow.
- Hàm `__stack_chk_fail()` kết thúc tiến trình với exit status `1`.
- Chương trình smoke test `canary`.
- Chương trình negative test `overflow`.
- Chương trình kiểm tra NULL và công cụ ghi/ phân tích 1000 mẫu địa chỉ.

## Luồng hoạt động

1. `allocproc()` trong `kernel/proc.c` sinh `p->stack_canary`.
2. Khi `exec()` thay image, kernel sinh guard mới; user process gọi system call `getcanary` tại `start()` trong `user/ulib.c`.
3. Kernel giữ PTE trang 0 không có quyền `PTE_U`; truy cập từ user gây page fault.
4. `random_u64()` cấp độ lệch cho stack, heap, mmap base và canary.
5. `start()` gán canary nhận được cho `__stack_chk_guard`; GCC kiểm tra giá trị trước khi protected function trả về.
6. Nếu canary sai, GCC gọi `__stack_chk_fail()` và xv6 kết thúc tiến trình bằng `exit(1)`.

`fork()` sao chép cả address space lẫn guard của tiến trình cha, nên kernel giữ cùng giá trị cho child để các stack frame đang hoạt động tiếp tục hợp lệ. Lần `exec()` tiếp theo tạo guard mới cho image mới.

## Thành phần chính

- `kernel/proc.h`: trường `stack_canary` trong `struct proc`.
- `kernel/proc.c`: cấp và giải phóng canary cùng vòng đời process.
- `kernel/exec.c`, `kernel/sysproc.c`: bố trí stack/heap và cấp địa chỉ mmap ngẫu nhiên.
- `kernel/sysproc.c`: implementation syscall `getcanary`.
- `kernel/syscall.c`, `kernel/syscall.h`: đăng ký và số syscall.
- `kernel/random.c`: nguồn sinh giá trị 64-bit.
- `user/ulib.c`: khởi tạo guard và xử lý canary mismatch.
- `user/canary.c`: test trường hợp bình thường.
- `user/exploit_overflow.c`: test cố tình ghi vượt buffer stack.
- `Makefile`: bật `-fstack-protector-strong` cho user program.
- `docs/report.md`: báo cáo thiết kế, kiểm thử và đánh giá.

`mmap()` hiện cấp một địa chỉ ảo ngẫu nhiên và ghi nhận VMA để kiểm tra ASLR; việc ánh xạ trang vật lý/file-backed chưa được triển khai.

## Build

Cần có RISC-V GCC toolchain và `qemu-system-riscv64`.

```sh
make clean
make
make fs.img
make qemu
```

Trong shell xv6:

```text
$ canary
$ overflow
$ nullderef
$ nulltest
$ entropy_dump
```

`nulltest` chạy phép dereference trong tiến trình con: trên xv6 gốc, nó báo exploit thành công; trên kernel hardened, tiến trình con bị page fault và chương trình báo đã chặn NULL.

Đo 1000 lần và phân tích số địa chỉ khác nhau/entropy cho Stack, Heap và mmap:

```sh
python3 scripts/measure_entropy.py
python3 scripts/analyze_entropy.py
```

Kết quả mong đợi:

- `canary` in dòng `Stack canary normal test passed` và thoát thành công.
- `overflow` chạy overflow có chủ đích trong child process. Parent chỉ báo test thành công khi child thoát với status `1` do canary mismatch; thông báo `ERROR` không được xuất hiện.
- `nullderef` phải bị kernel kết thúc do page fault khi đọc địa chỉ 0.
- `nulltest` phân biệt kết quả exploit NULL trên kernel gốc và kernel hardened.
- `entropy_dump` in địa chỉ Stack, Heap và mmap bằng tiếng Việt; ba địa chỉ được ghi vào CSV trong 1000 lần chạy.

## Kiểm tra assembly instrument

```sh
riscv64-unknown-elf-objdump -d user/_overflow
```

Trong assembly của `overflow_test`, cần thấy:

- load giá trị `__stack_chk_guard`;
- lưu guard vào stack-local;
- epilogue XOR/so sánh guard với bản giá trị trên stack;
- nhánh gọi `__stack_chk_fail`.

# xv6 Memory Hardening

This xv6 RISC-V fork implements memory-hardening exercises:

- User virtual page zero is left unmapped; a NULL dereference is killed instead
  of being serviced as a lazy allocation.
- `exec()` randomizes the stack gap and initial heap base. Anonymous `mmap()`
  allocations use a per-image randomized base below the reserved trapframe.
- The kernel uses a locked 64-bit PRNG for ASLR placement and process canaries.
- User programs are built with GCC stack protection. Each image gets a fresh
  process canary, exported through `getcanary()` to initialize the compiler
  guard; `fork()` inherits the guard.

The kernel PRNG is seeded from the RISC-V timer and an address. This is useful
for the xv6 exercise, but it is not a cryptographically secure entropy source.
The anonymous `mmap(int length)` interface is deliberately small: it maps
zero-filled read/write pages, has no file backing or `munmap()`, and is intended
to exercise randomized mapping placement rather than provide a full POSIX API.

## Build and run

Install a RISC-V GCC toolchain and `qemu-system-riscv64`, then run:

```sh
make -B kernel/kernel fs.img
make qemu
```

In the xv6 shell, run `canary`, `overflow`, `nullderef`, `aslrtest`, and
`entropy_dump`. The NULL test should be terminated by xv6; the stack overflow
test should report a canary mismatch.

## Measure ASLR

With QEMU and Python's `pexpect` module installed:

```sh
python3 scripts/measure_entropy.py
python3 scripts/analyze_entropy.py
```

The measurement program runs `entropy_dump` 1000 times in one xv6 boot and
records stack, heap, and anonymous-mmap addresses in
`scripts/entropy_data.csv`. The analyzer reports unique addresses and observed
Shannon entropy; this is an empirical distribution, not a proof of
cryptographic security.

See [docs/report.md](./docs/report.md) for design and validation details.

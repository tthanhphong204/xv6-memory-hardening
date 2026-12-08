# Memory hardening for xv6

## Implemented protections

### Unmapped page zero

User executables are linked at `0x1000`, and `exec()` begins image allocation
at `PGSIZE`. The kernel no longer creates a user mapping for address zero.
`vmfault()` rejects addresses below `PGSIZE`, so a NULL access cannot be
mistaken for a valid lazy `sbrk()` page.

### Stack, heap, and mmap randomization

Each successful `exec()` chooses an unmapped gap before the stack guard and a
separate unmapped gap after the stack. The stack pointer and first `sbrk()`
address therefore vary between images. The image also receives a randomized
anonymous-mmap base below the reserved trapframe. `mmap(int length)` maps
zero-filled read/write pages downward from that base. `fork()` copies VMA
metadata and mapped pages; `exec()` and process exit release old mappings.

### Kernel random source

`kernel/random.c` provides a lock-protected 64-bit xorshift PRNG seeded during
boot from the RISC-V timer and the PRNG state's address. ASLR and canary
generation share this source. The seed has limited entropy under emulation and
the PRNG is not cryptographically secure.

### Per-process stack canary

The kernel creates a 64-bit canary for each process, refreshes it for a new
image, and preserves it over `fork()`. The `getcanary()` system call initializes
the user `__stack_chk_guard` before `main()`. User programs are compiled with
`-fstack-protector-strong`; a mismatch enters `__stack_chk_fail()` and exits
the process.

## Validation

Build the kernel/filesystem and boot xv6:

```sh
make -B kernel/kernel fs.img
make qemu
```

In the xv6 shell:

- `nullderef` should be terminated following its page fault.
- `canary` should complete without a canary mismatch.
- `overflow` should detect the intentionally corrupted stack canary.
- `aslrtest` and `entropy_dump` should report distinct randomized locations
  across fresh executions.

Collect 1000 samples and analyze them:

```sh
python3 scripts/measure_entropy.py
python3 scripts/analyze_entropy.py
```

The CSV records stack, first heap allocation, and mmap addresses. Report unique
address counts and observed Shannon entropy as measurements of this PRNG
distribution. Do not interpret these measurements as cryptographic assurance.

On the current QEMU run, all 1000 rows were collected and the analyzer reported:

| Region | Unique addresses | Observed entropy |
|---|---:|---:|
| Stack | 64 | 5.93 bits |
| Heap | 116 | 6.61 bits |
| mmap | 629 | 9.13 bits |

## Scope and limitations

- The mmap interface only maps anonymous, zero-filled, read/write memory; it
  does not support file-backed mappings or `munmap()`.
- Stack canaries detect corruption when an instrumented function returns; they
  do not prevent arbitrary memory corruption.
- The overflow program validates canary detection on this hardened kernel; it
  has not been validated as a control-flow exploit against stock xv6.
- The timer/address-seeded PRNG is suitable for the educational xv6 target,
  not for security-sensitive production secrets.
- PIE and randomized executable load addresses are not implemented.

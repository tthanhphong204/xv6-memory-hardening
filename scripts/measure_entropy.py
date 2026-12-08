import pexpect
import re
import csv

def run_experiment(iterations=1000, output_file='scripts/entropy_data.csv'):
    if iterations <= 0:
        raise ValueError("iterations must be positive")

    print(f"Starting xv6 in QEMU to collect {iterations} samples...")
    child = pexpect.spawn('make qemu', encoding='utf-8', timeout=30)
    try:
        child.expect_exact("$ ")
        with open(output_file, mode='w', newline='') as file:
            writer = csv.writer(file, lineterminator='\n')
            writer.writerow(
                ['Run', 'Stack_Address', 'Heap_Address', 'Mmap_Address'])

            for i in range(1, iterations + 1):
                child.sendline('entropy_dump')
                child.expect_exact("$ ")
                output = child.before
                match = re.search(
                    r'ENTROPY_DUMP: stack_addr=(0x[0-9a-fA-F]+) '
                    r'heap_addr=(0x[0-9a-fA-F]+) '
                    r'mmap_addr=(0x[0-9a-fA-F]+)', output)
                if match is None:
                    raise RuntimeError(
                        f"Could not parse entropy_dump output at run {i}: "
                        f"{output!r}")
                writer.writerow(
                    [i, match.group(1), match.group(2), match.group(3)])
                if i % 100 == 0:
                    print(f"Collected {i}/{iterations} samples")
    finally:
        if child.isalive():
            child.send('\x01x')
            child.close(force=True)

    print(f"Finished. Results saved to {output_file}")

if __name__ == '__main__':
    run_experiment(1000, 'scripts/entropy_data.csv')
import csv
import math
from collections import Counter
import matplotlib.pyplot as plt

stack_pages = []
heap_pages = []
mmap_pages = []

with open('scripts/entropy_data.csv', 'r') as file:
    reader = csv.DictReader(file)
    for row in reader:
        # Đổi địa chỉ hex sang chỉ số trang (chia cho 4096) để trục hoành gọn hơn
        stack_pages.append(int(row['Stack_Address'], 16) // 4096)
        heap_pages.append(int(row['Heap_Address'], 16) // 4096)
        mmap_pages.append(int(row['Mmap_Address'], 16) // 4096)

def entropy(values):
    counts = Counter(values)
    total = len(values)
    return -sum((count / total) * math.log2(count / total) for count in counts.values())

fig, axes = plt.subplots(1, 3, figsize=(18, 5))

for axis, pages, label, color in zip(
    axes,
    (stack_pages, heap_pages, mmap_pages),
    ('Stack', 'Heap', 'mmap'),
    ('#2b7bba', '#2ca02c', '#d95f02'),
):
    axis.hist(pages, bins=50, color=color, edgecolor='black', alpha=0.8)
    axis.set_title(f'Phân bố địa chỉ {label} (Entropy: {entropy(pages):.2f} bits)')
    axis.set_xlabel('Chỉ số trang (Page Index)')
    axis.set_ylabel(f'Tần suất xuất hiện ({len(pages)} mẫu)')

plt.tight_layout()
plt.savefig('scripts/aslr_distribution.png', dpi=300)
print("Đã xuất biểu đồ tại: scripts/aslr_distribution.png")
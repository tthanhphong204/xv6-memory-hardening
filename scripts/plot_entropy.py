import csv
import matplotlib.pyplot as plt

stack_pages = []
heap_pages = []

with open('scripts/entropy_data.csv', 'r') as file:
    reader = csv.DictReader(file)
    for row in reader:
        # Đổi địa chỉ hex sang chỉ số trang (chia cho 4096) để trục hoành gọn hơn
        stack_pages.append(int(row['Stack_Address'], 16) // 4096)
        heap_pages.append(int(row['Heap_Address'], 16) // 4096)

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 5))

ax1.hist(stack_pages, bins=50, color='#2b7bba', edgecolor='black', alpha=0.8)
ax1.set_title('Phân bố địa chỉ Stack (Entropy: 6.92 bits)')
ax1.set_xlabel('Chỉ số trang (Page Index)')
ax1.set_ylabel('Tần suất xuất hiện (1000 mẫu)')

ax2.hist(heap_pages, bins=50, color='#2ca02c', edgecolor='black', alpha=0.8)
ax2.set_title('Phân bố địa chỉ Heap (Entropy: 7.23 bits)')
ax2.set_xlabel('Chỉ số trang (Page Index)')
ax2.set_ylabel('Tần suất xuất hiện (1000 mẫu)')

plt.tight_layout()
plt.savefig('scripts/aslr_distribution.png', dpi=300)
print("Đã xuất biểu đồ tại: scripts/aslr_distribution.png")
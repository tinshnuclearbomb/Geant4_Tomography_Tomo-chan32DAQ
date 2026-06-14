"""
Phân tích góc lệch muon từ dữ liệu energy deposit trên scintillator bars.

Nguyên lý:
- Từ bar nào được hit ở lớp TOP → xác định vị trí muon đi vào
- Từ bar nào được hit ở lớp BOTTOM → xác định vị trí muon đi ra
- Góc lệch = atan((pos_out - pos_in) / Δz)
"""

import uproot
import numpy as np
import matplotlib.pyplot as plt

# ========== GEOMETRY PARAMETERS (khớp với DetectorConstruction.cc) ==========
scSizeX = 2.5   # cm, bề rộng thanh
scGapX  = 0.2   # cm, khe giữa các thanh
nScBar  = 5
layerSizeX = nScBar * scSizeX + nScBar * scGapX  # 13.5 cm

# Vị trí tâm mỗi bar (index 0-4)
bar_positions = np.array([
    i * (scSizeX + scGapX) - layerSizeX / 2 + scSizeX / 2
    for i in range(nScBar)
])
print(f"Bar positions (cm): {bar_positions}")

# Khoảng cách Z giữa 2 layer
layerDistance = 20.0  # cm (mỗi layer cách tâm 20cm)
delta_z = 2 * layerDistance  # = 40 cm

# ========== CopyNo mapping (sau khi sửa code) ==========
# X bars: copyNo 0-19
#   Layer bottom (z=-20): X1=0-4, X2=5-9
#   Layer top    (z=+20): X1=10-14, X2=15-19
# Y bars: copyNo 20-29
#   Layer bottom: Y=20-24
#   Layer top:    Y=25-29

# Column names trong ROOT file
x_top_panel1 = [f"x0{i}_layertop_panel1_{i+1}" for i in range(5)]  # copyNo 10-14
x_top_panel2 = [f"x0{i}_layertop_panel2_{i+1}" for i in range(5)]  # copyNo 15-19
x_bot_panel1 = [f"x0{i}_layerbot_panel1_{i+1}" for i in range(5)]  # copyNo 0-4
x_bot_panel2 = [f"x0{i}_layerbot_panel2_{i+1}" for i in range(5)]  # copyNo 5-9
y_top = [f"y0{i}_layertop_panelY_{i+1}" for i in range(5)]          # copyNo 25-29
y_bot = [f"y0{i}_layerbot_panelY_{i+1}" for i in range(5)]          # copyNo 20-24

# ========== ĐỌC DỮ LIỆU ==========
import sys
filename = sys.argv[1] if len(sys.argv) > 1 else "build/Tomo_chan.root"
print(f"Reading {filename}...")

file = uproot.open(filename)
tree = file["edep"]
data = tree.arrays(library="np")

# Lấy tên cột thực tế từ file
actual_keys = list(data.keys())
print(f"Columns in file: {actual_keys[:5]}... (total {len(actual_keys)})")

# ========== TÍNH VỊ TRÍ TRÚNG BẰNG WEIGHTED AVERAGE ==========
def get_weighted_position(edep_bars, bar_pos):
    """
    Tính vị trí trúng bằng trung bình có trọng số (energy-weighted centroid).
    Trả về NaN nếu không có bar nào bị hit.
    """
    total_edep = np.sum(edep_bars, axis=1)
    mask = total_edep > 0

    positions = np.full(len(total_edep), np.nan)
    if np.any(mask):
        weighted = np.sum(edep_bars[mask] * bar_pos, axis=1)
        positions[mask] = weighted / total_edep[mask]
    return positions

# Lấy dữ liệu cho từng nhóm bar (sử dụng index trực tiếp)
# Vì tên cột có thể khớp hoặc không, dùng index an toàn hơn
all_cols = actual_keys

# Top X: trung bình panel1 + panel2
x_top_data = np.column_stack([data[all_cols[i]] for i in range(10, 20)])  # copyNo 10-19
x_top_p1 = np.column_stack([data[all_cols[i]] for i in range(10, 15)])
x_top_p2 = np.column_stack([data[all_cols[i]] for i in range(15, 20)])

# Bottom X
x_bot_data = np.column_stack([data[all_cols[i]] for i in range(0, 10)])   # copyNo 0-9
x_bot_p1 = np.column_stack([data[all_cols[i]] for i in range(0, 5)])
x_bot_p2 = np.column_stack([data[all_cols[i]] for i in range(5, 10)])

# Top Y, Bottom Y
y_top_data = np.column_stack([data[all_cols[i]] for i in range(25, 30)])  # copyNo 25-29
y_bot_data = np.column_stack([data[all_cols[i]] for i in range(20, 25)])  # copyNo 20-24

# Tính vị trí X ở top và bottom (dùng cả 2 panels gộp lại)
x_pos_top = get_weighted_position(x_top_p1 + x_top_p2, bar_positions)
x_pos_bot = get_weighted_position(x_bot_p1 + x_bot_p2, bar_positions)

# Tính vị trí Y ở top và bottom
y_pos_top = get_weighted_position(y_top_data, bar_positions)
y_pos_bot = get_weighted_position(y_bot_data, bar_positions)

# ========== TÍNH GÓC LỆCH ==========
# Chỉ tính cho event có hit ở CẢ top và bottom
valid_x = ~np.isnan(x_pos_top) & ~np.isnan(x_pos_bot)
valid_y = ~np.isnan(y_pos_top) & ~np.isnan(y_pos_bot)
valid_both = valid_x & valid_y

print(f"\nTotal events: {len(x_pos_top)}")
print(f"Events with X hit top+bottom: {np.sum(valid_x)} ({100*np.mean(valid_x):.1f}%)")
print(f"Events with Y hit top+bottom: {np.sum(valid_y)} ({100*np.mean(valid_y):.1f}%)")
print(f"Events with both X and Y:     {np.sum(valid_both)} ({100*np.mean(valid_both):.1f}%)")

# Góc lệch theo X và Y (radian → mrad)
theta_x = np.arctan2(x_pos_bot[valid_x] - x_pos_top[valid_x], delta_z) * 1000  # mrad
theta_y = np.arctan2(y_pos_bot[valid_y] - y_pos_top[valid_y], delta_z) * 1000  # mrad

# Góc tán xạ tổng hợp (cho event có cả X và Y)
dx = x_pos_bot[valid_both] - x_pos_top[valid_both]
dy = y_pos_bot[valid_both] - y_pos_top[valid_both]
theta_total = np.arctan2(np.sqrt(dx**2 + dy**2), delta_z) * 1000  # mrad

# ========== VẼ HISTOGRAM ==========
fig, axes = plt.subplots(2, 2, figsize=(12, 10))
fig.suptitle("Muon Scattering Angle Distribution", fontsize=14)

# Theta X
ax = axes[0, 0]
ax.hist(theta_x, bins=50, color='steelblue', edgecolor='black', alpha=0.7)
ax.set_xlabel("θ_x (mrad)")
ax.set_ylabel("Counts")
ax.set_title(f"X scattering angle (N={len(theta_x)})")
ax.axvline(0, color='red', linestyle='--', alpha=0.5)

# Theta Y
ax = axes[0, 1]
ax.hist(theta_y, bins=50, color='coral', edgecolor='black', alpha=0.7)
ax.set_xlabel("θ_y (mrad)")
ax.set_ylabel("Counts")
ax.set_title(f"Y scattering angle (N={len(theta_y)})")
ax.axvline(0, color='red', linestyle='--', alpha=0.5)

# Theta total
ax = axes[1, 0]
ax.hist(theta_total, bins=50, color='mediumseagreen', edgecolor='black', alpha=0.7)
ax.set_xlabel("|θ| (mrad)")
ax.set_ylabel("Counts")
ax.set_title(f"Total scattering angle (N={len(theta_total)})")

# 2D scatter
ax = axes[1, 1]
if len(dx) > 0:
    ax.scatter(dx, dy, alpha=0.3, s=5, color='purple')
    ax.set_xlabel("Δx (cm)")
    ax.set_ylabel("Δy (cm)")
    ax.set_title("Position shift: Bottom − Top")
    ax.axhline(0, color='gray', linestyle='--', alpha=0.3)
    ax.axvline(0, color='gray', linestyle='--', alpha=0.3)
    ax.set_aspect('equal')

plt.tight_layout()
plt.savefig("scattering_angle.png", dpi=150)
plt.show()

print(f"\nθ_x: mean={np.mean(theta_x):.2f} mrad, std={np.std(theta_x):.2f} mrad")
print(f"θ_y: mean={np.mean(theta_y):.2f} mrad, std={np.std(theta_y):.2f} mrad")
print(f"|θ|: mean={np.mean(theta_total):.2f} mrad, std={np.std(theta_total):.2f} mrad")
print(f"\nSaved: scattering_angle.png")

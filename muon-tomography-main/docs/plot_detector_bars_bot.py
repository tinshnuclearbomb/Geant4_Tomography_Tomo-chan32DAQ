import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
import numpy as np

def draw_bar(ax, center, size, color, alpha=0.8):
    cx, cy, cz = center
    dx, dy, dz = size
    x = [cx - dx/2, cx + dx/2]
    y = [cy - dy/2, cy + dy/2]
    z = [cz - dz/2, cz + dz/2]
    vertices = np.array([[x[0], y[0], z[0]], [x[1], y[0], z[0]], [x[1], y[1], z[0]], [x[0], y[1], z[0]],
                         [x[0], y[0], z[1]], [x[1], y[0], z[1]], [x[1], y[1], z[1]], [x[0], y[1], z[1]]])
    faces = [[vertices[j] for j in [0,1,2,3]],
             [vertices[j] for j in [4,5,6,7]],
             [vertices[j] for j in [0,1,5,4]],
             [vertices[j] for j in [2,3,7,6]],
             [vertices[j] for j in [1,2,6,5]],
             [vertices[j] for j in [4,7,3,0]]]
    poly = Poly3DCollection(faces, facecolors=color, alpha=alpha, edgecolor='k')
    ax.add_collection3d(poly)

def set_axes_equal(ax):
    x_limits = ax.get_xlim3d()
    y_limits = ax.get_ylim3d()
    z_limits = ax.get_zlim3d()
    x_range = abs(x_limits[1] - x_limits[0])
    y_range = abs(y_limits[1] - y_limits[0])
    z_range = abs(z_limits[1] - z_limits[0])
    max_range = max([x_range, y_range, z_range])
    x_middle = np.mean(x_limits)
    y_middle = np.mean(y_limits)
    z_middle = np.mean(z_limits)
    ax.set_xlim3d([x_middle - max_range/2, x_middle + max_range/2])
    ax.set_ylim3d([y_middle - max_range/2, y_middle + max_range/2])
    ax.set_zlim3d([z_middle - max_range/2, z_middle + max_range/2])

def plot_3panels_touching_bot(ax):
    n_bar = 6
    bar_length = 25.0  # cm
    bar_width  = 2.5   # cm
    bar_thick  = 1.3   # cm
    z0 = 10.0
    dz = bar_thick  # khoảng cách giữa các panel là 0
    colors = [
        '#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd', '#8c564b',
        '#e377c2', '#7f7f7f', '#bcbd22', '#17becf', '#a55194', '#393b79',
        '#aec7e8', '#ffbb78', '#98df8a', '#ff9896', '#c5b0d5', '#c49c94'
    ]
    color_idx = 0
    # VẼ PANEL Y TRƯỚC (bars dọc X, ở giữa)
    for i in range(n_bar):
        x = (i - (n_bar-1)/2) * bar_width
        draw_bar(ax, (x, 0, z0 + dz), (bar_width, bar_length, bar_thick), colors[color_idx % len(colors)])
        color_idx += 1
    # Sau đó vẽ X1 (bars dọc Y)
    for i in range(n_bar):
        y = (i - (n_bar-1)/2) * bar_width
        draw_bar(ax, (0, y, z0), (bar_length, bar_width, bar_thick), colors[color_idx % len(colors)])
        color_idx += 1
    # Sau đó vẽ X2 (bars dọc Y)
    for i in range(n_bar):
        y = (i - (n_bar-1)/2) * bar_width
        draw_bar(ax, (0, y, z0 + 2*dz), (bar_length, bar_width, bar_thick), colors[color_idx % len(colors)])
        color_idx += 1

def main():
    fig = plt.figure(figsize=(10,7))
    ax = fig.add_subplot(111, projection='3d')
    plot_3panels_touching_bot(ax)
    ax.set_title('BOT layer: 3 panels (X1, Y, X2) - 6 bars each, all bars different colors (gap=0)')
    ax.set_xlabel('X (cm)')
    ax.set_ylabel('Y (cm)')
    ax.set_zlabel('Z (cm)')
    ax.set_xlim(-20, 20)
    ax.set_ylim(-20, 20)
    ax.set_zlim(7, 15)
    set_axes_equal(ax)
    ax.view_init(elev=20, azim=30)
    plt.tight_layout()
    plt.show()

if __name__ == '__main__':
    main()

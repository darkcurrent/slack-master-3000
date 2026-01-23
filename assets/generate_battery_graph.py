import matplotlib.pyplot as plt
import numpy as np

# LUT data from battery_manager.cpp
DISCHARGE_LUT = [
    0,   1,   1,   2,   2,   3,   3,   4,   4,   5,   # 0-9
    5,   6,   6,   7,   7,   8,   8,   9,   10,  10,  # 10-19
    10,  11,  11,  12,  12,  13,  13,  14,  15,  15,  # 20-29
    16,  16,  17,  18,  18,  19,  20,  21,  22,  23,  # 30-39
    24,  25,  26,  27,  28,  29,  30,  31,  33,  34,  # 40-49
    35,  37,  38,  40,  41,  43,  45,  47,  49,  51,  # 50-59
    53,  55,  57,  59,  61,  63,  65,  68,  70,  72,  # 60-69
    74,  76,  79,  81,  83,  85,  88,  90,  92,  94,  # 70-79
    95,  96,  97,  98,  99,  100, 100, 100, 100, 100, # 80-89
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100, # 90-99
    100                                               # 100
]

# Create figure with dark theme
plt.style.use('dark_background')
fig, ax = plt.subplots(figsize=(10, 6))

# X axis: Internal (actual) battery level
internal_levels = np.arange(101)
# Y axis: Reported (displayed) battery level
reported_levels = np.array(DISCHARGE_LUT)

# Plot the curve
ax.plot(internal_levels, reported_levels, 'c-', linewidth=2.5, label='SlackMaster 3000 Curve')
ax.plot(internal_levels, internal_levels, 'w--', linewidth=1, alpha=0.5, label='Linear (Boring)')

# Fill the difference
ax.fill_between(internal_levels, reported_levels, internal_levels, 
                where=(reported_levels > internal_levels), alpha=0.3, color='green', label='Over-estimation Zone')
ax.fill_between(internal_levels, reported_levels, internal_levels, 
                where=(reported_levels < internal_levels), alpha=0.3, color='red', label='Panic Zone')

# Annotations
ax.annotate('"Still at 100%!"', xy=(90, 100), xytext=(70, 105),
            fontsize=10, color='lightgreen',
            arrowprops=dict(arrowstyle='->', color='lightgreen', lw=1.5))
ax.annotate('"Wait, already 5%?!"', xy=(15, 8), xytext=(25, 25),
            fontsize=10, color='salmon',
            arrowprops=dict(arrowstyle='->', color='salmon', lw=1.5))

# Labels and title
ax.set_xlabel('Internal Battery Capacity (%)', fontsize=12)
ax.set_ylabel('Reported Battery Level (%)', fontsize=12)
ax.set_title('SlackMaster 3000 - "Logitech-Style" Battery Curve', fontsize=14, fontweight='bold')

# Grid and legend
ax.grid(True, alpha=0.3)
ax.legend(loc='lower right', fontsize=9)

# Axis limits
ax.set_xlim(0, 105)
ax.set_ylim(0, 110)

# Save to assets folder
plt.tight_layout()
plt.savefig('battery_curve.png', dpi=150)
print("Graph saved to battery_curve.png")

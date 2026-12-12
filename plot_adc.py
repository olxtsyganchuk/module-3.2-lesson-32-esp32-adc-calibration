
import glob
import sys
import matplotlib.pyplot as plt

# Беремо перший файл у папці logs/
files = sorted(glob.glob("logs/*"))
if not files:
    sys.exit("У папці logs/ немає файлів.")
log_path = files[0]
print(f"Читаю лог: {log_path}")

# Межі ділянок нелінійності (за даними таблиці)
LOW_END = 1300     # до цього RAW відносна похибка > 5 %
HIGH_START = 3700  # від цього RAW формула завищує напругу, далі насичення
RAW_MAX = 4095

raw, u_man, u_cal, err = [], [], [], []
with open(log_path) as f:
    for line in f:
        parts = line.split()
        if len(parts) == 4 and parts[0].isdigit():
            raw.append(int(parts[0]))
            u_man.append(float(parts[1]))
            u_cal.append(int(parts[2]))
            err.append(float(parts[3]))

# Сортуємо за RAW для чистої кривої
data = sorted(zip(raw, u_man, u_cal, err))
raw, u_man, u_cal, err = zip(*data)

def shade(ax, with_labels):
    ax.axvspan(0, LOW_END, color="orange", alpha=0.12,
               label="Похибка > 5 %" if with_labels else None)
    ax.axvspan(HIGH_START, RAW_MAX, color="red", alpha=0.12,
               label="Завищення / насичення" if with_labels else None)

# Графік 1: U_manual і U_cali від RAW
fig, ax = plt.subplots(figsize=(9, 5))
ax.plot(raw, u_man, label="U_manual (лінійний розрахунок)", linestyle="--")
ax.plot(raw, u_cal, label="U_cali (Curve Fitting ESP32-S3)", linewidth=2)
shade(ax, True)
ax.set_xlabel("RAW (12 біт)")
ax.set_ylabel("Напруга, мВ")
ax.set_title("Залежність U_manual та U_cali від RAW (ESP32-S3, 12 дБ)")
ax.grid(True, alpha=0.3)
ax.legend()
fig.tight_layout()
fig.savefig("images/voltage_vs_raw.png", dpi=150)

# Графік 2: похибка від RAW
fig, ax = plt.subplots(figsize=(9, 4))
ax.plot(raw, err, color="crimson", linewidth=2, label="Похибка Error (%)")
ax.axhline(5, color="gray", linestyle=":", label="5 %")
shade(ax, False)
ax.set_xlabel("RAW (12 біт)")
ax.set_ylabel("Похибка, %")
ax.set_title("Відносна похибка розрахунку напруги без калібрування")
ax.grid(True, alpha=0.3)
ax.legend()
fig.tight_layout()
fig.savefig("images/error_vs_raw.png", dpi=150)

print("Збережено в images/voltage_vs_raw.png та images/error_vs_raw.png")


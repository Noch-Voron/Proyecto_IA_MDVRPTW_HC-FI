import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.colors as mcolors
import numpy as np

file = "C1_6_1_seed67_a0.1_initial"

df = pd.read_csv(file + ".csv")

fig, ax = plt.subplots(figsize=(12, 12))

grupos = list(df.groupby(["deposito_id", "vehiculo"]))
n_rutas = len(grupos)

# Colores más suaves usando pastel o Set3
if n_rutas <= 12:
    cmap = plt.cm.Set3
elif n_rutas <= 20:
    cmap = plt.cm.tab20b
else:
    # Para muchas rutas: HSV con saturación reducida
    colores_hsv = [(i/n_rutas, 0.5, 0.5) for i in range(n_rutas)]  # s=0.5, v=0.8 → menos brillante
    colores = [mcolors.hsv_to_rgb(c) for c in colores_hsv]
    cmap = None

if cmap is not None:
    colores = [cmap(i / n_rutas) for i in range(n_rutas)]

for idx, ((dep, veh), grupo) in enumerate(grupos):
    grupo = grupo.sort_values("orden")
    ax.plot(grupo["x"], grupo["y"], marker="o", linestyle="-", 
            linewidth=1.5, markersize=8,
            label=f"{dep} Veh.{veh}", color=colores[idx], alpha=0.8)

# Resaltar depósitos
depositos = df[df["tipo"] == "deposito"].drop_duplicates("nodo_id")
ax.scatter(depositos["x"], depositos["y"], s=300, marker="s", color="black", zorder=5)
for _, row in depositos.iterrows():
    ax.annotate(row["nodo_id"], (row["x"], row["y"]), 
                textcoords="offset points", xytext=(5,5),
                fontsize=10, fontweight="bold", color="red")

ax.set_title("Solución MDVRPTW", fontsize=14, fontweight="bold")
ax.set_xlabel("X Coordinate")
ax.set_ylabel("Y Coordinate")
ax.legend(fontsize=6, loc="best", ncol=3)
ax.grid(True, linestyle="--", alpha=0.5)
plt.savefig(file + ".png", dpi=150, bbox_inches="tight")
plt.show()
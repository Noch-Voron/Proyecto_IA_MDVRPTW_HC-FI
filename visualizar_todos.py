# visualizar_todos.py
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.colors as mcolors
import numpy as np
import os
import glob

def graficar_solucion(csv_path, output_path, titulo):
    try:
        df = pd.read_csv(csv_path)
    except Exception as e:
        print(f"Error leyendo {csv_path}: {e}")
        return

    fig, ax = plt.subplots(figsize=(12, 12))

    grupos = list(df.groupby(["deposito_id", "vehiculo"]))
    n_rutas = len(grupos)

    if n_rutas <= 12:
        colores = [plt.cm.Set3(i / n_rutas) for i in range(n_rutas)]
    elif n_rutas <= 20:
        colores = [plt.cm.tab20b(i / n_rutas) for i in range(n_rutas)]
    else:
        colores_hsv = [(i/n_rutas, 0.5, 0.8) for i in range(n_rutas)]
        colores = [mcolors.hsv_to_rgb(c) for c in colores_hsv]

    for idx, ((dep, veh), grupo) in enumerate(grupos):
        grupo = grupo.sort_values("orden")
        ax.plot(grupo["x"], grupo["y"], marker="o", linestyle="-",
                linewidth=1, markersize=4,
                label=f"{dep} Veh.{veh}", color=colores[idx], alpha=0.7)

    depositos = df[df["tipo"] == "deposito"].drop_duplicates("nodo_id")
    ax.scatter(depositos["x"], depositos["y"], s=300, marker="s", color="black", zorder=5)
    for _, row in depositos.iterrows():
        ax.annotate(row["nodo_id"], (row["x"], row["y"]),
                    textcoords="offset points", xytext=(5,5),
                    fontsize=10, fontweight="bold", color="red")

    ax.set_title(titulo, fontsize=14, fontweight="bold")
    ax.set_xlabel("X Coordinate")
    ax.set_ylabel("Y Coordinate")
    ax.legend(fontsize=6, loc="best", ncol=3)
    ax.grid(True, linestyle="--", alpha=0.5)
    plt.savefig(output_path, dpi=150, bbox_inches="tight")
    plt.close()
    print(f"Guardado: {output_path}")


# Recorrer todos los CSV en resultados/
for csv_path in glob.glob("resultados/**/*.csv", recursive=True):
    output_path = csv_path.replace(".csv", ".png")
    
    # Extraer nombre de instancia para el título
    nombre = os.path.basename(csv_path).replace(".csv", "")
    tipo = "Inicial" if "_initial" in nombre else "Mejor Solución"
    instancia = nombre.split("_seed")[0]
    titulo = f"{instancia} — {tipo}"
    
    graficar_solucion(csv_path, output_path, titulo)

print("Listo — todos los PNG generados.")
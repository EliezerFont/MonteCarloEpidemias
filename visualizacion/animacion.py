import numpy as np
import matplotlib.pyplot as plt

from matplotlib.animation import FuncAnimation, PillowWriter
from matplotlib.colors import ListedColormap
from matplotlib.patches import Patch

FILAS = 1000
COLUMNAS = 1000

# Cargar las matrices guardadas
secuencial = np.fromfile(
    "resultados/secuencial.bin",
    dtype=np.uint8
).reshape(-1, FILAS, COLUMNAS)

paralelo = np.fromfile(
    "resultados/paralelo.bin",
    dtype=np.uint8
).reshape(-1, FILAS, COLUMNAS)

# Validar igualdad de las matrices
if not np.array_equal(secuencial, paralelo):
    raise ValueError("Las matrices son diferentes.")

print("Matrices identicas en ambas simulaciones.")

colores = ListedColormap([
    "#3498db",
    "#e74c3c",
    "#2ecc71",
    "#555555"
])

fig, axes = plt.subplots(
    1, 2,
    figsize=(12, 7)
)

imagen1 = axes[0].imshow(
    secuencial[0],
    cmap=colores,
    vmin=0,
    vmax=3,
    interpolation="nearest"
)

imagen2 = axes[1].imshow(
    paralelo[0],
    cmap=colores,
    vmin=0,
    vmax=3,
    interpolation="nearest"
)

axes[0].set_title("Version secuencial")
axes[1].set_title("Version paralela - 8 hilos")

for ax in axes:
    ax.axis("off")

titulo = fig.suptitle(
    "Simulacion Monte-Carlo - Dia 0",
    fontsize=16
)

leyenda = [
    Patch(color="#3498db", label="Susceptible"),
    Patch(color="#e74c3c", label="Infectado"),
    Patch(color="#2ecc71", label="Recuperado"),
    Patch(color="#555555", label="Fallecido")
]

fig.legend(
    handles=leyenda,
    loc="lower center",
    ncol=4
)

plt.tight_layout(rect=[0, 0.08, 1, 0.92])


def actualizar(frame):

    imagen1.set_data(secuencial[frame])
    imagen2.set_data(paralelo[frame])

    titulo.set_text(
        f"Simulacion Monte-Carlo - Dia {frame * 5}"
    )

    return imagen1, imagen2, titulo


animacion = FuncAnimation(
    fig,
    actualizar,
    frames=len(secuencial),
    interval=150,
    blit=False
)

animacion.save(
    "visualizacion/comparacion.gif",
    writer=PillowWriter(fps=7),
    dpi=90
)

plt.close()

print("Animacion generada correctamente.")
import subprocess
import re
import pandas as pd
import matplotlib.pyplot as plt
import statistics

REPETICIONES = 5
HILOS = [1, 2, 4, 8]

resultados = []


def ejecutar(comando):

    proceso = subprocess.run(
        comando,
        capture_output=True,
        text=True,
        check=True
    )

    coincidencia = re.search(
        r"Tiempo de ejecucion:\s*([\d.eE+-]+)",
        proceso.stdout
    )

    if coincidencia:
        return float(coincidencia.group(1))

    raise Exception("No se pudo obtener el tiempo.")


# Pruebas secuenciales
print("=== VERSION SECUENCIAL ===")

tiempos_secuenciales = []

for i in range(REPETICIONES):

    tiempo = ejecutar([
        "secuencial/simulacion.exe"
    ])

    tiempos_secuenciales.append(tiempo)

    print(f"Prueba {i + 1}: {tiempo:.6f} segundos")


tiempo_secuencial = statistics.mean(
    tiempos_secuenciales
)

print(f"Promedio secuencial: {tiempo_secuencial:.6f} s")


# Pruebas paralelas
for hilos in HILOS:

    print(f"\n=== PARALELO CON {hilos} HILOS ===")

    tiempos = []

    for i in range(REPETICIONES):

        tiempo = ejecutar([
            "paralelo/simulacion.exe",
            str(hilos)
        ])

        tiempos.append(tiempo)

        print(f"Prueba {i + 1}: {tiempo:.6f} segundos")

    promedio = statistics.mean(tiempos)

    resultados.append({
        "Hilos": hilos,
        "TiempoPromedio": promedio,
        "TiempoMinimo": min(tiempos),
        "TiempoMaximo": max(tiempos),
        "SpeedupSecuencial": tiempo_secuencial / promedio
    })


# Crear DataFrame
df = pd.DataFrame(resultados)

# Strong Scaling: referencia paralela con un hilo
tiempo_un_hilo = df.loc[
    df["Hilos"] == 1,
    "TiempoPromedio"
].iloc[0]

df["Speedup"] = (
    tiempo_un_hilo / df["TiempoPromedio"]
)

df["Eficiencia"] = (
    df["Speedup"] / df["Hilos"]
) * 100

df["TiempoSecuencial"] = tiempo_secuencial

# Guardar CSV
df.to_csv(
    "resultados/tiempos.csv",
    index=False
)

print("\n=== RESULTADOS FINALES ===")
print(df.to_string(index=False))


# Grafica de Speed-up
plt.figure(figsize=(10, 6))

plt.plot(
    df["Hilos"],
    df["Speedup"],
    marker="o",
    linewidth=2,
    label="Speed-up real"
)

plt.plot(
    HILOS,
    HILOS,
    linestyle="--",
    label="Speed-up ideal"
)

plt.title("Strong Scaling - Simulacion Monte-Carlo")
plt.xlabel("Cantidad de hilos")
plt.ylabel("Speed-up")
plt.xticks(HILOS)
plt.grid(alpha=0.3)
plt.legend()
plt.tight_layout()

plt.savefig(
    "resultados/speedup.png",
    dpi=300
)

plt.close()


# Grafica de tiempos
plt.figure(figsize=(10, 6))

plt.bar(
    ["Secuencial"] + [str(h) for h in HILOS],
    [tiempo_secuencial] + df["TiempoPromedio"].tolist()
)

plt.title("Comparacion de tiempos de ejecucion")
plt.xlabel("Configuracion de hilos")
plt.ylabel("Tiempo promedio (segundos)")
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()

plt.savefig(
    "resultados/tiempos.png",
    dpi=300
)

plt.close()

print("\nArchivos generados correctamente.")
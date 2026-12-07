import pandas as pd

secuencial = pd.read_csv("resultados/secuencial.csv")
paralelo = pd.read_csv("resultados/paralelo.csv")

# Comparar ambas simulaciones
if secuencial.equals(paralelo):
    print("VALIDACION EXITOSA")
    print("Ambas simulaciones producen resultados identicos.")
    print(f"Registros comparados: {len(secuencial)}")
else:
    print("ERROR: Los resultados son diferentes.")

# Validar la conservacion de la poblacion
for nombre, datos in [
    ("Secuencial", secuencial),
    ("Paralelo", paralelo)
]:
    poblacion = (
        datos["Susceptibles"]
        + datos["Infectados"]
        + datos["Recuperados"]
        + datos["Fallecidos"]
    )

    if (poblacion == 1000000).all():
        print(f"{nombre}: poblacion constante correcta.")
    else:
        print(f"{nombre}: error en la poblacion.")

    if (datos["Acumulados"] == 1000000 - datos["Susceptibles"]).all():
        print(f"{nombre}: infectados acumulados correctos.")
    else:
        print(f"{nombre}: error en los acumulados.")
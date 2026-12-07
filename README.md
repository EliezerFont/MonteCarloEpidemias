# Simulación Monte-Carlo de Epidemias Paralela

## Descripción del proyecto

Este proyecto implementa una simulación Monte-Carlo de propagación de epidemias utilizando un modelo epidemiológico SIRD sobre una grilla bidimensional de 1,000 × 1,000 celdas, representando una población de un millón de personas durante 365 días.

Se desarrollaron dos versiones, una secuencial y otra paralela mediante OpenMP, con el propósito de comparar su rendimiento y comprobar la consistencia de sus resultados.

## Objetivos

- Simular la propagación de una epidemia mediante probabilidades.
- Implementar una versión secuencial y otra paralela.
- Distribuir la grilla en bloques utilizando ghost cells.
- Aplicar reducciones paralelas para las estadísticas globales.
- Evaluar el rendimiento mediante Strong Scaling.
- Visualizar la evolución de la epidemia mediante una animación comparativa.

## Tecnologías utilizadas

- C++
- OpenMP
- Python
- NumPy
- Pandas
- Matplotlib
- Pillow
- Visual Studio Code
- GCC

## Modelo epidemiológico

Se utiliza el modelo SIRD, compuesto por cuatro estados:

- **S:** Susceptible.
- **I:** Infectado.
- **R:** Recuperado.
- **D:** Fallecido.

### Parámetros de simulación

| Parámetro | Valor |
|---|---:|
| Población | 1,000,000 |
| Dimensiones | 1000 × 1000 |
| Duración | 365 días |
| Infectados iniciales | 100 |
| Probabilidad de contagio por vecino | 25% |
| Probabilidad de recuperación diaria | 10% |
| Probabilidad de muerte diaria | 1% |
| Semilla aleatoria | 42 |

Los datos de población son sintéticos y generados mediante procedimientos aleatorios. No corresponden a una epidemia real.

## Implementación paralela

La grilla se divide en bloques de filas distribuidos entre los hilos de OpenMP. Cada bloque contiene ghost cells que permiten consultar las filas fronterizas de los bloques vecinos.

Se utilizan dos matrices para evitar condiciones de carrera, un generador aleatorio determinista para garantizar la reproducibilidad y operaciones de reducción para calcular las estadísticas globales.

## Compilación y ejecución

### Versión secuencial

```bash
g++ secuencial/main.cpp -O3 -std=c++17 -o secuencial/simulacion.exe
```

```powershell
.\secuencial\simulacion.exe
```

### Versión paralela

```bash
g++ paralelo/main.cpp -O3 -std=c++17 -fopenmp -o paralelo/simulacion.exe
```

```powershell
.\paralelo\simulacion.exe 8
```

El argumento indica la cantidad de hilos utilizados.

### Dependencias de Python

```bash
python -m pip install numpy pandas matplotlib pillow
```

### Validación

```bash
python validar.py
```

### Experimentos de rendimiento

```bash
python benchmark.py
```

### Generación de la animación

```bash
python visualizacion/animacion.py
```

## Resultados de la simulación

| Indicador | Resultado |
|---|---:|
| Susceptibles finales | 17 |
| Infectados finales | 0 |
| Recuperados | 908,860 |
| Fallecidos | 91,123 |
| Infectados acumulados | 999,983 |
| R0 estimado | 6.00602 |

Ambas implementaciones produjeron estadísticas idénticas en los 366 registros correspondientes a los días 0–365.

## Experimentos de Strong Scaling

Se realizaron cinco ejecuciones por configuración, manteniendo constante el tamaño del problema.

El tiempo promedio de la versión secuencial fue de 1.516394 segundos.

| Hilos | Tiempo promedio (s) | Speed-up | Eficiencia |
|---:|---:|---:|---:|
| 1 | 1.843674 | 1.00x | 100% |
| 2 | 1.088232 | 1.69x | 84.71% |
| 4 | 0.659821 | 2.79x | 69.86% |
| 8 | 0.495617 | 3.72x | 46.50% |

El speed-up se calculó utilizando como referencia la versión paralela con un hilo. Las mediciones se realizaron antes de incorporar la exportación de fotogramas.

### Gráfica de Speed-up

![Speed-up](resultados/speedup.png)

### Comparación de tiempos

![Tiempos de ejecución](resultados/tiempos.png)

## Visualización de la epidemia

La siguiente animación compara la evolución espacial de la epidemia en las versiones secuencial y paralela.

![Animación comparativa](visualizacion/comparacion.gif)

## Conclusión

La implementación paralela mediante OpenMP permitió reducir significativamente el tiempo de ejecución sin alterar los resultados epidemiológicos. La configuración de ocho hilos obtuvo el mejor rendimiento, alcanzando una aceleración de 3.72 veces respecto a la versión paralela con un hilo y de 3.06 veces respecto a la versión secuencial.

Los resultados demuestran las ventajas de aplicar técnicas de programación paralela en simulaciones computacionales de gran escala.

## Autor

**Carlos Eliezer Font de Jesús**

- Instituto Tecnológico de las Américas (ITLA).
- Tecnólogo en Desarrollo de Software.
- Asignatura: Programación Paralela.
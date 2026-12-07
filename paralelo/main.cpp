#include <iostream>
#include <vector>
#include <random>
#include <fstream>
#include <chrono>
#include <cstdint>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstdlib>
#include <omp.h>

using namespace std;

const int FILAS = 1000;
const int COLUMNAS = 1000;
const int DIAS = 365;
const int POBLACION = FILAS * COLUMNAS;
const int INFECTADOS_INICIALES = 100;

const double CONTAGIO = 0.25;
const double RECUPERACION = 0.10;
const double MUERTE = 0.01;

const uint64_t SEMILLA = 42;

enum Estado {
    SUSCEPTIBLE = 0,
    INFECTADO = 1,
    RECUPERADO = 2,
    FALLECIDO = 3
};

// Mismo generador que la version secuencial
double aleatorio(int dia, int posicion) {

    uint64_t x = SEMILLA
        + static_cast<uint64_t>(dia) * POBLACION
        + posicion;

    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    x = x ^ (x >> 31);

    return (x >> 11) * (1.0 / 9007199254740992.0);
}

// Contar vecinos dentro del bloque local
int contarVecinos(
    const vector<int>& bloque,
    int fila,
    int columna
) {
    int infectados = 0;

    for (int df = -1; df <= 1; df++) {
        for (int dc = -1; dc <= 1; dc++) {

            if (df == 0 && dc == 0)
                continue;

            int f = fila + df;
            int c = columna + dc;

            if (c >= 0 && c < COLUMNAS) {

                if (bloque[f * COLUMNAS + c] == INFECTADO)
                    infectados++;
            }
        }
    }

    return infectados;
}

double calcularR0() {

    double suma = 0.0;

    double q = RECUPERACION + MUERTE;

    double transmision =
        CONTAGIO / (CONTAGIO + q - CONTAGIO * q);

    #pragma omp parallel for collapse(2) reduction(+:suma)
    for (int fila = 0; fila < FILAS; fila++) {

        for (int columna = 0; columna < COLUMNAS; columna++) {

            int vecinos = 0;

            for (int df = -1; df <= 1; df++) {

                for (int dc = -1; dc <= 1; dc++) {

                    if (df == 0 && dc == 0)
                        continue;

                    int f = fila + df;
                    int c = columna + dc;

                    if (f >= 0 && f < FILAS &&
                        c >= 0 && c < COLUMNAS) {

                        vecinos++;
                    }
                }
            }

            suma += vecinos * transmision;
        }
    }

    return suma / POBLACION;
}

void guardarFrame(
    ofstream& archivo,
    const vector<int>& grilla
) {
    vector<unsigned char> frame(POBLACION);

    for (int i = 0; i < POBLACION; i++) {
        frame[i] = static_cast<unsigned char>(grilla[i]);
    }

    archivo.write(
        reinterpret_cast<const char*>(frame.data()),
        frame.size()
    );
}

int main(int argc, char* argv[]) {

    int hilos = 4;

    if (argc > 1) {
        hilos = atoi(argv[1]);
    }

    if (hilos < 1 || hilos > FILAS) {
        cerr << "Cantidad de hilos invalida." << endl;
        return 1;
    }

    omp_set_dynamic(0);
    omp_set_num_threads(hilos);

    vector<int> grilla(POBLACION, SUSCEPTIBLE);
    vector<int> siguiente(POBLACION, SUSCEPTIBLE);

    vector<int> posiciones(POBLACION);

    iota(posiciones.begin(), posiciones.end(), 0);

    mt19937 generador(SEMILLA);

    shuffle(
        posiciones.begin(),
        posiciones.end(),
        generador
    );

    for (int i = 0; i < INFECTADOS_INICIALES; i++) {
        grilla[posiciones[i]] = INFECTADO;
    }

    ofstream archivo("resultados/paralelo.csv");

    if (!archivo.is_open()) {
        cerr << "Error al crear el archivo CSV." << endl;
        return 1;
    }

    archivo << "Dia,Susceptibles,Infectados,"
            << "Recuperados,Fallecidos,Acumulados\n";

    int acumulados = INFECTADOS_INICIALES;

    archivo << 0 << ","
            << POBLACION - INFECTADOS_INICIALES << ","
            << INFECTADOS_INICIALES << ",0,0,"
            << acumulados << "\n";

    ofstream frames(
    "resultados/paralelo.bin",
    ios::binary
);

guardarFrame(frames, grilla);

    auto inicio = chrono::steady_clock::now();

    double r0 = calcularR0();

    for (int dia = 1; dia <= DIAS; dia++) {

        int nuevosInfectados = 0;

        // Actualizacion paralela de la grilla
        #pragma omp parallel reduction(+:nuevosInfectados)
        {
            int id = omp_get_thread_num();
            int totalHilos = omp_get_num_threads();

            // Distribucion de filas
            int filaInicio = id * FILAS / totalHilos;

            int filaFin = (id + 1) * FILAS / totalHilos;

            int cantidadFilas = filaFin - filaInicio;

            // Bloque local con dos ghost cells
            vector<int> bloque(
                (cantidadFilas + 2) * COLUMNAS,
                SUSCEPTIBLE
            );

            // Copiar las filas del bloque
            for (int f = 0; f < cantidadFilas; f++) {

                copy_n(
                    grilla.begin()
                        + (filaInicio + f) * COLUMNAS,

                    COLUMNAS,

                    bloque.begin()
                        + (f + 1) * COLUMNAS
                );
            }

            // Ghost cell superior
            if (filaInicio > 0) {

                copy_n(
                    grilla.begin()
                        + (filaInicio - 1) * COLUMNAS,

                    COLUMNAS,

                    bloque.begin()
                );
            }

            // Ghost cell inferior
            if (filaFin < FILAS) {

                copy_n(
                    grilla.begin()
                        + filaFin * COLUMNAS,

                    COLUMNAS,

                    bloque.begin()
                        + (cantidadFilas + 1) * COLUMNAS
                );
            }

            // Actualizar las personas del bloque
            for (int f = 1; f <= cantidadFilas; f++) {

                for (int c = 0; c < COLUMNAS; c++) {

                    int filaGlobal = filaInicio + f - 1;

                    int posicion =
                        filaGlobal * COLUMNAS + c;

                    int estado =
                        bloque[f * COLUMNAS + c];

                    double probabilidad =
                        aleatorio(dia, posicion);

                    siguiente[posicion] = estado;

                    if (estado == SUSCEPTIBLE) {

                        int vecinos =
                            contarVecinos(bloque, f, c);

                        double riesgo =
                            1.0 - pow(
                                1.0 - CONTAGIO,
                                vecinos
                            );

                        if (probabilidad < riesgo) {

                            siguiente[posicion] = INFECTADO;

                            nuevosInfectados++;
                        }
                    }

                    else if (estado == INFECTADO) {

                        if (probabilidad < MUERTE) {

                            siguiente[posicion] = FALLECIDO;
                        }

                        else if (
                            probabilidad < MUERTE + RECUPERACION
                        ) {

                            siguiente[posicion] = RECUPERADO;
                        }
                    }
                }
            }
        }

        grilla.swap(siguiente);

        if (dia % 5 == 0) {
    guardarFrame(frames, grilla);
}

        acumulados += nuevosInfectados;

        int susceptibles = 0;
        int infectados = 0;
        int recuperados = 0;
        int fallecidos = 0;

        // Reduccion paralela de estadisticas globales
        #pragma omp parallel for reduction(+:susceptibles,infectados,recuperados,fallecidos)
        for (int i = 0; i < POBLACION; i++) {

            switch (grilla[i]) {

                case SUSCEPTIBLE:
                    susceptibles++;
                    break;

                case INFECTADO:
                    infectados++;
                    break;

                case RECUPERADO:
                    recuperados++;
                    break;

                case FALLECIDO:
                    fallecidos++;
                    break;
            }
        }

        archivo << dia << ","
                << susceptibles << ","
                << infectados << ","
                << recuperados << ","
                << fallecidos << ","
                << acumulados << "\n";

        if (dia % 30 == 0 || dia == DIAS) {

            cout << "Dia " << dia
                 << " | S: " << susceptibles
                 << " | I: " << infectados
                 << " | R: " << recuperados
                 << " | D: " << fallecidos
                 << endl;
        }
    }

    auto fin = chrono::steady_clock::now();

    double tiempo =
        chrono::duration<double>(fin - inicio).count();

    archivo.close();
    frames.close();

    cout << "\nSimulacion paralela finalizada." << endl;

    cout << "Hilos solicitados: " << hilos << endl;

    cout << "Infectados acumulados: "
         << acumulados << endl;

    cout << "Tiempo de ejecucion: "
         << tiempo << " segundos." << endl;

    cout << "R0 estimado: " << r0 << endl;

    return 0;
}
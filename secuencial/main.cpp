#include <iostream>
#include <vector>
#include <random>
#include <fstream>
#include <chrono>
#include <cstdint>
#include <algorithm>
#include <numeric>
#include <cmath>

using namespace std;

// Configuracion de la simulacion
const int FILAS = 1000;
const int COLUMNAS = 1000;
const int DIAS = 365;
const int POBLACION = FILAS * COLUMNAS;
const int INFECTADOS_INICIALES = 100;

const double CONTAGIO = 0.25;
const double RECUPERACION = 0.10;
const double MUERTE = 0.01;

const uint64_t SEMILLA = 42;

// Estados de las personas
enum Estado {
    SUSCEPTIBLE = 0,
    INFECTADO = 1,
    RECUPERADO = 2,
    FALLECIDO = 3
};

// Generador aleatorio determinista por celda y dia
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

// Contar vecinos infectados
int contarVecinos(
    const vector<int>& grilla,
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

            if (f >= 0 && f < FILAS &&
                c >= 0 && c < COLUMNAS) {

                if (grilla[f * COLUMNAS + c] == INFECTADO)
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

int main() {

    vector<int> grilla(POBLACION, SUSCEPTIBLE);
    vector<int> siguiente(POBLACION, SUSCEPTIBLE);

    // Seleccionar infectados iniciales aleatoriamente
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

    // Archivo de resultados
    ofstream archivo("resultados/secuencial.csv");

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
    "resultados/secuencial.bin",
    ios::binary
);

guardarFrame(frames, grilla);

    auto inicio = chrono::steady_clock::now();

    double r0 = calcularR0();

    // Simulacion durante 365 dias
    for (int dia = 1; dia <= DIAS; dia++) {

        int nuevosInfectados = 0;

        for (int fila = 0; fila < FILAS; fila++) {
            for (int columna = 0;
                 columna < COLUMNAS;
                 columna++) {

                int posicion = fila * COLUMNAS + columna;

                int estado = grilla[posicion];

                double probabilidad =
                    aleatorio(dia, posicion);

                siguiente[posicion] = estado;

                // Persona susceptible
                if (estado == SUSCEPTIBLE) {

                    int vecinos = contarVecinos(
                        grilla, fila, columna
                    );

                    double riesgo =
                        1.0 - pow(1.0 - CONTAGIO, vecinos);

                    if (probabilidad < riesgo) {

                        siguiente[posicion] = INFECTADO;

                        nuevosInfectados++;
                    }
                }

                // Persona infectada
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

        grilla.swap(siguiente);

        if (dia % 5 == 0) {
    guardarFrame(frames, grilla);
}

        acumulados += nuevosInfectados;

        int susceptibles = 0;
        int infectados = 0;
        int recuperados = 0;
        int fallecidos = 0;

        // Estadisticas globales
        for (int estado : grilla) {

            switch (estado) {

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

    cout << "\nSimulacion secuencial finalizada." << endl;

    cout << "Infectados acumulados: "
         << acumulados << endl;

    cout << "Tiempo de ejecucion: "
         << tiempo << " segundos." << endl;

    cout << "R0 estimado: " << r0 << endl;

    return 0;
}
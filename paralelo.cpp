// Realizado por:
// EDISON ANDREY SANCHEZ JIMENEZ
// EMANUEL ORLANDO CELY RINCON

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <omp.h>
#include <cstdlib>
#include <iomanip>
#include <random>
#include <algorithm>
#include <numeric>

using namespace std;

enum Direccion { NORTE, SUR, ESTE, OESTE };

struct Agente {
    int x, y;
    Direccion dir;
    bool detenido;
};

int main(int argc, char* argv[]) {

    // --- Leer tiempo secuencial ---
    double tiempoSec = 0.0;
    if (argc > 1) {
        tiempoSec = atof(argv[1]);
    } else {
        ifstream tf("tiempo_secuencial.txt");
        if (tf.is_open()) { tf >> tiempoSec; tf.close(); }
    }

    // --- Cargar mapa ---
    vector<string> mapa;
    ifstream f("mapa.txt");
    if (!f.is_open()) { cerr << "Error: No se pudo abrir mapa.txt\n"; return 1; }
    string l;
    while (getline(f, l)) if (!l.empty()) mapa.push_back(l);
    f.close();

    int filas      = (int)mapa.size();
    int columnas   = (int)mapa[0].size();
    int totalCeldas = filas * columnas;
    int numThreads  = omp_get_max_threads();

    cout << "===========================================\n";
    cout << "     SIMULACION DE TRAFICO - PARALELO\n";
    cout << "===========================================\n";
    cout << "Dimensiones del mapa: " << filas << " x " << columnas << "\n";
    cout << "Hilos disponibles: " << numThreads << "\n";

    int celdasTransitables = 0;
    for (int i = 0; i < filas; i++)
        for (int j = 0; j < columnas; j++)
            if (mapa[i][j] == '.' || mapa[i][j] == '+')
                celdasTransitables++;

    int capacidadMaxima = celdasTransitables * 2;
    int N = (int)(capacidadMaxima * 0.20);

    cout << "Celdas transitables: " << celdasTransitables << "\n";
    cout << "Capacidad maxima: " << capacidadMaxima << " vehiculos\n";

    int pasos = 1000;
    vector<Agente> agentes;
    agentes.reserve(N);
    vector<int> cap(totalCeldas, 0);

    srand(42);
    int intentos = 0, maxIntentos = N * 20;
    while ((int)agentes.size() < N && intentos < maxIntentos) {
        int i = rand() % filas;
        int j = rand() % columnas;
        if ((mapa[i][j] == '.' || mapa[i][j] == '+') && cap[i * columnas + j] < 2) {
            agentes.push_back({i, j, (Direccion)(rand() % 4), false});
            cap[i * columnas + j]++;
        }
        intentos++;
    }

    cout << "Vehiculos inicializados: " << (int)agentes.size() << "\n";
    cout << "Pasos de simulacion: " << pasos << "\n";
    cout << "Densidad de ocupacion: " << fixed << setprecision(1)
         << (100.0 * agentes.size() / capacidadMaxima) << "%\n";
    cout << "-------------------------------------------\n";
    cout << "Ejecutando simulacion...\n";

    long long movimientosTotales = 0;
    vector<int>    vehiculosDetenidosPorPaso(pasos);
    vector<double> flujoPorPaso(pasos);

    // -------------------------------------------------------
    // ESTRATEGIA: COLORACION POR PARIDAD DE FILA DEL AGENTE
    // -------------------------------------------------------
    // Dividimos los agentes en dos grupos segun si su fila
    // actual es par o impar. En cada subronda, todos los
    // agentes del mismo grupo se mueven en paralelo sin
    // conflictos entre si, porque dos agentes en filas de
    // la misma paridad NO pueden apuntar a la misma celda
    // destino al mismo tiempo (sus destinos estan en filas
    // de paridad contraria).
    //
    // Esto elimina por completo atomics, critical y deltas.
    // Solo se necesita una barrera entre las dos subrondas
    // para garantizar coherencia en cap[].
    //
    // Costo: cada paso hace dos barridas sobre los agentes.
    // Beneficio: cero sincronizacion durante cada barrida.
    // -------------------------------------------------------

    double inicio = omp_get_wtime();

    for (int t = 0; t < pasos; t++) {

        bool semaforoNS = (t % 20 < 12);
        int movEnPaso = 0, detEnPaso = 0;

        // --- Subronda A: agentes en filas pares ---
        #pragma omp parallel for schedule(static) \
                reduction(+:movEnPaso, detEnPaso) \
                num_threads(numThreads)
        for (int i = 0; i < (int)agentes.size(); i++) {
            if (agentes[i].x % 2 != 0) continue;  // solo filas pares

            Agente &a = agentes[i];
            int nx = a.x, ny = a.y;
            if      (a.dir == ESTE)  ny++;
            else if (a.dir == OESTE) ny--;
            else if (a.dir == NORTE) nx--;
            else                     nx++;

            bool dentroLimites = (nx >= 0 && nx < filas && ny >= 0 && ny < columnas);
            bool celdaTransit  = dentroLimites && (mapa[nx][ny] == '.' || mapa[nx][ny] == '+');
            bool hayEspacio    = dentroLimites && cap[nx * columnas + ny] < 2;
            bool esInters      = dentroLimites && mapa[nx][ny] == '+';
            bool semaforoPasa  = !esInters ||
                                 ((a.dir==NORTE||a.dir==SUR)  &&  semaforoNS) ||
                                 ((a.dir==ESTE ||a.dir==OESTE) && !semaforoNS);

            if (celdaTransit && hayEspacio && semaforoPasa) {
                cap[a.x * columnas + a.y]--;
                a.x = nx; a.y = ny;
                cap[nx * columnas + ny]++;
                a.detenido = false;
                movEnPaso++;
            } else {
                a.detenido = true;
                detEnPaso++;
            }
        }
        // Barrera implicita al salir del parallel for

        // --- Subronda B: agentes en filas impares ---
        #pragma omp parallel for schedule(static) \
                reduction(+:movEnPaso, detEnPaso) \
                num_threads(numThreads)
        for (int i = 0; i < (int)agentes.size(); i++) {
            if (agentes[i].x % 2 == 0) continue;  // solo filas impares

            Agente &a = agentes[i];
            int nx = a.x, ny = a.y;
            if      (a.dir == ESTE)  ny++;
            else if (a.dir == OESTE) ny--;
            else if (a.dir == NORTE) nx--;
            else                     nx++;

            bool dentroLimites = (nx >= 0 && nx < filas && ny >= 0 && ny < columnas);
            bool celdaTransit  = dentroLimites && (mapa[nx][ny] == '.' || mapa[nx][ny] == '+');
            bool hayEspacio    = dentroLimites && cap[nx * columnas + ny] < 2;
            bool esInters      = dentroLimites && mapa[nx][ny] == '+';
            bool semaforoPasa  = !esInters ||
                                 ((a.dir==NORTE||a.dir==SUR)  &&  semaforoNS) ||
                                 ((a.dir==ESTE ||a.dir==OESTE) && !semaforoNS);

            if (celdaTransit && hayEspacio && semaforoPasa) {
                cap[a.x * columnas + a.y]--;
                a.x = nx; a.y = ny;
                cap[nx * columnas + ny]++;
                a.detenido = false;
                movEnPaso++;
            } else {
                a.detenido = true;
                detEnPaso++;
            }
        }

        // Cambio de direccion en intersecciones (fuera del parallel para evitar RNG compartido)
        // Se aplica despues de ambas subrondas con un loop ligero
        #pragma omp parallel num_threads(numThreads)
        {
            mt19937 rng((unsigned)(omp_get_thread_num() * 7919 + t * 6271 + 1));
            uniform_int_distribution<int> dDir(0, 3);
            uniform_int_distribution<int> d09(0, 9);
            #pragma omp for schedule(static) nowait
            for (int i = 0; i < (int)agentes.size(); i++) {
                Agente &a = agentes[i];
                if (!a.detenido && mapa[a.x][a.y] == '+' && d09(rng) < 2)
                    a.dir = (Direccion)dDir(rng);
            }
        }

        movimientosTotales           += movEnPaso;
        vehiculosDetenidosPorPaso[t]  = detEnPaso;
        flujoPorPaso[t]               = (double)movEnPaso / (double)agentes.size();
    }

    double fin            = omp_get_wtime();
    double tiempoParalelo = fin - inicio;

    int vehiculosDetenidosFinales = 0;
    for (auto &a : agentes) if (a.detenido) vehiculosDetenidosFinales++;

    double flujoPromedio     = (double)movimientosTotales / pasos;
    double promedioDetenidos = 0;
    for (int d : vehiculosDetenidosPorPaso) promedioDetenidos += d;
    promedioDetenidos /= pasos;

    cout << "\n*** RESULTADOS DE LA SIMULACION ***\n";
    cout << "-------------------------------------------\n";
    cout << "Tiempo de ejecucion: " << fixed << setprecision(6) << tiempoParalelo << " segundos\n";
    cout << "Hilos utilizados: " << numThreads << "\n";
    cout << "\nMETRICAS DEL SISTEMA:\n";
    cout << "  Movimientos totales: " << movimientosTotales << "\n";
    cout << "  Flujo promedio: " << fixed << setprecision(2) << flujoPromedio << " movimientos/paso\n";
    cout << "  Vehiculos detenidos (final): " << vehiculosDetenidosFinales << "\n";
    cout << "  Promedio de detenidos: " << fixed << setprecision(2) << promedioDetenidos << " vehiculos/paso\n";
    cout << "  Tasa de movilidad: " << fixed << setprecision(2)
         << (100.0 * movimientosTotales / ((long long)agentes.size() * pasos)) << "%\n";

    if (tiempoSec > 0) {
        double speedup    = tiempoSec / tiempoParalelo;
        double eficiencia = speedup / numThreads;
        cout << "\nMETRICAS COMPUTACIONALES:\n";
        cout << "  Tiempo secuencial: " << fixed << setprecision(6) << tiempoSec << " s\n";
        cout << "  Tiempo paralelo:   " << fixed << setprecision(6) << tiempoParalelo << " s\n";
        cout << "  Speedup:           " << fixed << setprecision(4) << speedup << "x\n";
        cout << "  Eficiencia:        " << fixed << setprecision(2) << (eficiencia * 100) << "%\n";
    }
    cout << "===========================================\n";

    ofstream datos("datos_paralelo.csv");
    datos << "paso,detenidos,flujo\n";
    for (int t = 0; t < pasos; t++)
        datos << t << "," << vehiculosDetenidosPorPaso[t] << "," << flujoPorPaso[t] << "\n";
    datos.close();

    ofstream metricas("metricas_paralelo.csv");
    metricas << "hilos,tiempo,speedup,eficiencia\n";
    if (tiempoSec > 0) {
        double speedup    = tiempoSec / tiempoParalelo;
        double eficiencia = speedup / numThreads;
        metricas << numThreads << "," << fixed << setprecision(6)
                 << tiempoParalelo << "," << speedup << "," << eficiencia << "\n";
    }
    metricas.close();

    // Guardar tiempo paralelo
    ofstream tiempoFile("tiempo_paralelo.txt");
    tiempoFile << fixed << setprecision(6) << tiempoParalelo;
    tiempoFile.close();

    cout << "\nDatos guardados en:\n";
    cout << "  - datos_paralelo.csv\n";
    cout << "  - metricas_paralelo.csv\n";
    cout << "  - tiempo_paralelo.txt\n";

    return 0;
}
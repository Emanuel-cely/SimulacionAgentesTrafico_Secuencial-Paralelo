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

using namespace std;

enum Direccion { NORTE, SUR, ESTE, OESTE };

struct Agente {
    int x, y;
    Direccion dir;
    bool detenido;
};

int main(int argc, char* argv[]) {
    double tiempoSec = 0.0;
    if (argc > 1) {
        tiempoSec = atof(argv[1]);
    } else {
        ifstream tf("tiempo_secuencial.txt");
        if (tf.is_open()) {
            tf >> tiempoSec;
            tf.close();
        }
    }

    vector<string> mapa;
    ifstream f("mapa.txt");
    if (!f.is_open()) {
        cerr << "Error: No se pudo abrir mapa.txt\n";
        return 1;
    }
    
    string l;
    while (getline(f, l)) {
        if (!l.empty()) mapa.push_back(l);
    }
    f.close();

    int filas = mapa.size();
    int columnas = mapa[0].size();
    int numThreads = omp_get_max_threads();

    cout << "===========================================\n";
    cout << "     SIMULACION DE TRAFICO - PARALELO\n";
    cout << "===========================================\n";
    cout << "Dimensiones del mapa: " << filas << " x " << columnas << "\n";
    cout << "Hilos disponibles: " << numThreads << "\n";

    int celdasTransitables = 0;
    for (int i = 0; i < filas; i++) {
        for (int j = 0; j < columnas; j++) {
            if (mapa[i][j] == '.' || mapa[i][j] == '+') {
                celdasTransitables++;
            }
        }
    }
    
    int capacidadMaxima = celdasTransitables * 2;
    int N = (int)(capacidadMaxima * 0.5);
    
    cout << "Celdas transitables: " << celdasTransitables << "\n";
    cout << "Capacidad maxima: " << capacidadMaxima << " vehiculos\n";

    int pasos = 10000;
    vector<Agente> agentes;
    vector<vector<int>> capacidad(filas, vector<int>(columnas, 0));

    srand(1);
    int intentos = 0;
    int maxIntentos = N * 10;
    
    while (agentes.size() < N && intentos < maxIntentos) {
        int i = rand() % filas;
        int j = rand() % columnas;
        
        if ((mapa[i][j] == '.' || mapa[i][j] == '+') && capacidad[i][j] < 2) {
            agentes.push_back({i, j, (Direccion)(rand() % 4), false});
            capacidad[i][j]++;
        }
        intentos++;
    }

    cout << "Vehiculos inicializados: " << agentes.size() << "\n";
    cout << "Pasos de simulacion: " << pasos << "\n";
    cout << "Densidad de ocupacion: " << fixed << setprecision(1) 
         << (100.0 * agentes.size() / capacidadMaxima) << "%\n";
    cout << "-------------------------------------------\n";

    long long movimientosTotales = 0;
    vector<int> vehiculosDetenidosPorPaso(pasos);
    vector<double> flujoPorPaso(pasos);

    double inicio = omp_get_wtime();

    for (int t = 0; t < pasos; t++) {
        bool semaforoVerde = (t % 10 < 6);
        
        int movimientosEnPaso = 0;
        int detenidosEnPaso = 0;
        
        vector<vector<int>> nuevaCapacidad = capacidad;
        vector<Agente> nuevosEstados = agentes;

        #pragma omp parallel
        {
            unsigned int seed = omp_get_thread_num() + t * numThreads + 1;
            mt19937 rng(seed);
            uniform_int_distribution<int> dist(0, 9);
            uniform_int_distribution<int> distDir(0, 3);
            
            int movLocal = 0;
            int detLocal = 0;

            #pragma omp for nowait
            for (int i = 0; i < agentes.size(); i += 2) {
                Agente &a = nuevosEstados[i];
                int nx = a.x, ny = a.y;

                if (a.dir == ESTE) ny++;
                else if (a.dir == OESTE) ny--;
                else if (a.dir == NORTE) nx--;
                else if (a.dir == SUR) nx++;

                bool dentroLimites = (nx >= 0 && nx < filas && ny >= 0 && ny < columnas);
                bool celdaTransitable = dentroLimites && (mapa[nx][ny] == '.' || mapa[nx][ny] == '+');
                bool semaforoPasa = !dentroLimites || mapa[nx][ny] != '+' || semaforoVerde;

                if (celdaTransitable && semaforoPasa && capacidad[nx][ny] < 2) {
                    #pragma omp critical
                    {
                        if (nuevaCapacidad[nx][ny] < 2) {
                            nuevaCapacidad[a.x][a.y]--;
                            a.x = nx;
                            a.y = ny;
                            nuevaCapacidad[nx][ny]++;
                            a.detenido = false;
                            movLocal++;
                            
                            if (mapa[nx][ny] == '+' && dist(rng) < 3) {
                                a.dir = (Direccion)distDir(rng);
                            }
                        } else {
                            a.detenido = true;
                            detLocal++;
                        }
                    }
                } else {
                    a.detenido = true;
                    detLocal++;
                }
            }
            
            #pragma omp atomic
            movimientosEnPaso += movLocal;
            #pragma omp atomic
            detenidosEnPaso += detLocal;
        }

        capacidad = nuevaCapacidad;

        nuevaCapacidad = capacidad;
        
        #pragma omp parallel
        {
            unsigned int seed = omp_get_thread_num() + t * numThreads + 2;
            mt19937 rng(seed);
            uniform_int_distribution<int> dist(0, 9);
            uniform_int_distribution<int> distDir(0, 3);
            
            int movLocal = 0;
            int detLocal = 0;

            #pragma omp for nowait
            for (int i = 1; i < agentes.size(); i += 2) {
                Agente &a = nuevosEstados[i];
                int nx = a.x, ny = a.y;

                if (a.dir == ESTE) ny++;
                else if (a.dir == OESTE) ny--;
                else if (a.dir == NORTE) nx--;
                else if (a.dir == SUR) nx++;

                bool dentroLimites = (nx >= 0 && nx < filas && ny >= 0 && ny < columnas);
                bool celdaTransitable = dentroLimites && (mapa[nx][ny] == '.' || mapa[nx][ny] == '+');
                bool semaforoPasa = !dentroLimites || mapa[nx][ny] != '+' || semaforoVerde;

                if (celdaTransitable && semaforoPasa && capacidad[nx][ny] < 2) {
                    #pragma omp critical
                    {
                        if (nuevaCapacidad[nx][ny] < 2) {
                            nuevaCapacidad[a.x][a.y]--;
                            a.x = nx;
                            a.y = ny;
                            nuevaCapacidad[nx][ny]++;
                            a.detenido = false;
                            movLocal++;
                            
                            if (mapa[nx][ny] == '+' && dist(rng) < 3) {
                                a.dir = (Direccion)distDir(rng);
                            }
                        } else {
                            a.detenido = true;
                            detLocal++;
                        }
                    }
                } else {
                    a.detenido = true;
                    detLocal++;
                }
            }
            
            #pragma omp atomic
            movimientosEnPaso += movLocal;
            #pragma omp atomic
            detenidosEnPaso += detLocal;
        }

        agentes = nuevosEstados;
        capacidad = nuevaCapacidad;

        movimientosTotales += movimientosEnPaso;
        vehiculosDetenidosPorPaso[t] = detenidosEnPaso;
        flujoPorPaso[t] = (double)movimientosEnPaso / agentes.size();
    }

    double fin = omp_get_wtime();
    double tiempoParalelo = fin - inicio;

    int vehiculosDetenidosFinales = 0;
    for (auto &a : agentes) {
        if (a.detenido) vehiculosDetenidosFinales++;
    }

    double flujoPromedio = (double)movimientosTotales / pasos;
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
         << (100.0 * movimientosTotales / (agentes.size() * pasos)) << "%\n";

    if (tiempoSec > 0) {
        double speedup = tiempoSec / tiempoParalelo;
        double eficiencia = speedup / numThreads;
        
        cout << "\nMETRICAS COMPUTACIONALES:\n";
        cout << "  Tiempo secuencial: " << fixed << setprecision(6) << tiempoSec << " s\n";
        cout << "  Tiempo paralelo: " << fixed << setprecision(6) << tiempoParalelo << " s\n";
        cout << "  Speedup: " << fixed << setprecision(4) << speedup << "x\n";
        cout << "  Eficiencia: " << fixed << setprecision(4) << (eficiencia * 100) << "%\n";
    }
    cout << "===========================================\n";

    ofstream datos("datos_paralelo.csv");
    datos << "paso,detenidos,flujo\n";
    for (int t = 0; t < pasos; t++) {
        datos << t << "," << vehiculosDetenidosPorPaso[t] << "," << flujoPorPaso[t] << "\n";
    }
    datos.close();

    ofstream metricas("metricas_paralelo.csv");
    metricas << "hilos,tiempo,speedup,eficiencia\n";
    if (tiempoSec > 0) {
        double speedup = tiempoSec / tiempoParalelo;
        double eficiencia = speedup / numThreads;
        metricas << numThreads << "," << fixed << setprecision(6) << tiempoParalelo 
                 << "," << speedup << "," << eficiencia << "\n";
    }
    metricas.close();

    cout << "\nDatos guardados en:\n";
    cout << "  - datos_paralelo.csv\n";
    cout << "  - metricas_paralelo.csv\n";

    return 0;
}
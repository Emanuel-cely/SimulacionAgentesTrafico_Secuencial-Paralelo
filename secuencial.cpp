// Realizado por:
// EDISON ANDREY SANCHEZ JIMENEZ
// EMANUEL ORLANDO CELY RINCON

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <chrono>
#include <cstdlib>
#include <iomanip>

using namespace std;

enum Direccion { NORTE, SUR, ESTE, OESTE };

struct Agente {
    int x, y;
    Direccion dir;
    bool detenido;
};

int main() {
    vector<string> mapa;
    ifstream f("mapa.txt");
    if (!f.is_open()) { cerr << "Error: No se pudo abrir mapa.txt\n"; return 1; }
    string l;
    while (getline(f, l)) if (!l.empty()) mapa.push_back(l);
    f.close();

    int filas    = (int)mapa.size();
    int columnas = (int)mapa[0].size();

    cout << "===========================================\n";
    cout << "    SIMULACION DE TRAFICO - SECUENCIAL\n";
    cout << "===========================================\n";
    cout << "Dimensiones del mapa: " << filas << " x " << columnas << "\n";

    int celdasTransitables = 0;
    for (int i = 0; i < filas; i++)
        for (int j = 0; j < columnas; j++)
            if (mapa[i][j] == '.' || mapa[i][j] == '+')
                celdasTransitables++;

    int capacidadMaxima = celdasTransitables * 2;
    int N = (int)(capacidadMaxima * 0.20);

    cout << "Celdas transitables: " << celdasTransitables << "\n";
    cout << "Capacidad maxima: " << capacidadMaxima << " vehiculos\n";
    cout << "Vehiculos a simular (20%): " << N << "\n";

    vector<int> cap(filas * columnas, 0);
    int pasos = 1000;
    vector<Agente> agentes;
    agentes.reserve(N);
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

    auto inicio = chrono::high_resolution_clock::now();

    for (int t = 0; t < pasos; t++) {
        bool semaforoNS = (t % 20 < 12);

        int movEnPaso = 0, detEnPaso = 0;

        for (auto &a : agentes) {
            int nx = a.x, ny = a.y;
            if      (a.dir == ESTE)  ny++;
            else if (a.dir == OESTE) ny--;
            else if (a.dir == NORTE) nx--;
            else                     nx++;

            bool dentroLimites = (nx >= 0 && nx < filas && ny >= 0 && ny < columnas);
            bool celdaTransit  = dentroLimites && (mapa[nx][ny] == '.' || mapa[nx][ny] == '+');
            bool hayEspacio    = dentroLimites && cap[nx * columnas + ny] < 2;

            bool esInterseccion = dentroLimites && mapa[nx][ny] == '+';
            bool semaforoPasa   = !esInterseccion ||
                                  ((a.dir == NORTE || a.dir == SUR)  &&  semaforoNS) ||
                                  ((a.dir == ESTE  || a.dir == OESTE) && !semaforoNS);

            if (celdaTransit && hayEspacio && semaforoPasa) {
                cap[a.x * columnas + a.y]--;
                a.x = nx; a.y = ny;
                cap[nx * columnas + ny]++;
                a.detenido = false;
                movEnPaso++;
                movimientosTotales++;

                if (mapa[nx][ny] == '+' && rand() % 10 < 2)
                    a.dir = (Direccion)(rand() % 4);
            } else {
                a.detenido = true;
                detEnPaso++;
            }
        }

        vehiculosDetenidosPorPaso[t] = detEnPaso;
        flujoPorPaso[t] = (double)movEnPaso / (double)agentes.size();
    }

    auto fin = chrono::high_resolution_clock::now();
    double tiempo = chrono::duration<double>(fin - inicio).count();

    int vehiculosDetenidosFinales = 0;
    for (auto &a : agentes) if (a.detenido) vehiculosDetenidosFinales++;

    double flujoPromedio     = (double)movimientosTotales / pasos;
    double promedioDetenidos = 0;
    for (int d : vehiculosDetenidosPorPaso) promedioDetenidos += d;
    promedioDetenidos /= pasos;

    cout << "\n*** RESULTADOS DE LA SIMULACION ***\n";
    cout << "-------------------------------------------\n";
    cout << "Tiempo de ejecucion: " << fixed << setprecision(6) << tiempo << " segundos\n";
    cout << "\nMETRICAS DEL SISTEMA:\n";
    cout << "  Movimientos totales: " << movimientosTotales << "\n";
    cout << "  Flujo promedio: " << fixed << setprecision(2) << flujoPromedio << " movimientos/paso\n";
    cout << "  Vehiculos detenidos (final): " << vehiculosDetenidosFinales << "\n";
    cout << "  Promedio de detenidos: " << fixed << setprecision(2) << promedioDetenidos << " vehiculos/paso\n";
    cout << "  Tasa de movilidad: " << fixed << setprecision(2)
         << (100.0 * movimientosTotales / ((long long)agentes.size() * pasos)) << "%\n";
    cout << "===========================================\n";

    ofstream datos("datos_secuencial.csv");
    datos << "paso,detenidos,flujo\n";
    for (int t = 0; t < pasos; t++)
        datos << t << "," << vehiculosDetenidosPorPaso[t] << "," << flujoPorPaso[t] << "\n";
    datos.close();

    // Guardar tiempo para que el paralelo calcule speedup
    ofstream tiempoFile("tiempo_secuencial.txt");
    tiempoFile << fixed << setprecision(6) << tiempo;
    tiempoFile.close();

    cout << "\nDatos guardados en:\n";
    cout << "  - datos_secuencial.csv\n";
    cout << "  - tiempo_secuencial.txt\n";

    return 0;
}
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "lector.h"
#include "planificadores.h"
#include "reporte.h"

using namespace std;

int main(int argc, char* argv[]) {
    // Sin argumentos se leen los procesos del sistema; con un argumento, de un CSV.
    vector<Proceso> procesos;
    if (argc > 1) {
        procesos = leerCsv(argv[1]);
    } else {
        procesos = leerProcesos(10);
    }

    if (procesos.empty()) {
        cout << "No hay procesos para planificar.\n";
        return 1;
    }

    filesystem::create_directories("salida");
    guardarCsv("salida/procesos.csv", procesos);

    cout << "1. Round Robin\n"
              << "2. SRTF\n"
              << "3. Prioridad con envejecimiento\n"
              << "4. CFS\n"
              << "Elige un planificador: ";
    int opcion = 0;
    cin >> opcion;

    vector<Tramo> linea;
    string nombre;
    int quantum = 0;

    if (opcion == 1) {
        cout << "Quantum: ";
        cin >> quantum;
        if (quantum < 1) {
            cout << "El quantum debe ser mayor que 0.\n";
            return 1;
        }
        linea = roundRobin(procesos, quantum);
        nombre = "round_robin";
    } else if (opcion == 2) {
        linea = srtf(procesos);
        nombre = "srtf";
    } else if (opcion == 3) {
        linea = porPrioridad(procesos);
        nombre = "prioridad";
    } else if (opcion == 4) {
        linea = cfs(procesos);
        nombre = "cfs";
    } else {
        cout << "Opción no válida.\n";
        return 1;
    }

    if (linea.empty()) {
        cout << "Este planificador todavía no está implementado.\n";
        return 0;
    }

    mostrarGantt(linea);
    mostrarTabla(procesos, linea);
    guardarLineaDeTiempo("salida/" + nombre + ".csv", linea);
    guardarMetricas("salida/" + nombre + "_metricas.csv",
                    "salida/" + nombre + "_resumen.csv",
                    nombre,
                    quantum,
                    procesos,
                    linea);
    return 0;
}

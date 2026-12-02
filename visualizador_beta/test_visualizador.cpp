#include <iostream>
#include <vector>

#include "proceso.h"
#include "visualizador.h"

using namespace std;

int main() {
    vector<Proceso> procesos = {
        {1, "P1", 0, 8, 2},
        {2, "P2", 1, 4, 0},
        {3, "P3", 2, 9, 3},
        {4, "P4", 3, 5, 1}
    };

    vector<Tramo> lineaRR = {
        {1, 0, 4},
        {2, 4, 8},
        {3, 8, 12},
        {4, 12, 16},
        {1, 16, 20},
        {3, 20, 24},
        {4, 24, 25},
        {3, 25, 26}
    };

    cout << ">>> PRUEBA 1: Round Robin (Q=4) sobre ejemplo.csv\n";
    mostrarGanttBeta(lineaRR);
    mostrarTablaBeta(procesos, lineaRR);
    guardarLineaDeTiempoBeta("salida/test_round_robin.csv", lineaRR);

    vector<Proceso> procesosConHuecos = {
        {101, "systemd-journald", 2, 4, 0},
        {205, "firefox-esr", 9, 3, -5}
    };

    vector<Tramo> lineaConHuecos = {
        {101, 2, 6},
        {205, 9, 12}
    };

    cout << "\n>>> PRUEBA 2: Procesos simulados con huecos IDLE\n";
    mostrarGanttBeta(lineaConHuecos);
    mostrarTablaBeta(procesosConHuecos, lineaConHuecos);
    guardarLineaDeTiempoBeta("salida/test_idle.csv", lineaConHuecos);

    return 0;
}

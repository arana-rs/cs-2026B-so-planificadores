#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "proceso.h"
#include "visualizador.h"

using namespace std;
using namespace visualizador;

namespace {

vector<ResultadoPlanificador> cargarResultadosReales() {
    vector<ResultadoPlanificador> resultados;
    vector<Proceso> procesos = leerProcesosSalida("salida/procesos.csv");
    if (procesos.empty()) return resultados;

    const vector<pair<string, string>> fuentes = {
        {"Round Robin", "salida/round_robin.csv"},
        {"SRTF", "salida/srtf.csv"},
        {"Prioridad con envejecimiento", "salida/prioridad.csv"},
        {"CFS simplificado", "salida/cfs.csv"}
    };

    for (const auto& [nombre, ruta] : fuentes) {
        if (!filesystem::exists(ruta)) continue;
        vector<Tramo> linea = leerLineaDeTiempoSalida(ruta);
        if (!linea.empty()) {
            resultados.push_back({nombre, procesos, linea});
        }
    }

    return resultados;
}

vector<ResultadoPlanificador> construirDemo() {
    vector<Proceso> procesos = {
        {1, "P1", 0, 8, 2},
        {2, "P2", 1, 4, 0},
        {3, "P3", 2, 9, 3},
        {4, "P4", 3, 5, 1}
    };

    vector<Tramo> lineaRR = {
        {1, 0, 4}, {2, 4, 8}, {3, 8, 12}, {4, 12, 16},
        {1, 16, 20}, {3, 20, 24}, {4, 24, 25}, {3, 25, 26}
    };

    vector<Tramo> lineaSRTF = {
        {1, 0, 1}, {2, 1, 5}, {4, 5, 10}, {1, 10, 17}, {3, 17, 26}
    };

    vector<Tramo> lineaCFS = {
        {1, 0, 2}, {2, 2, 3}, {3, 3, 4}, {4, 4, 5}, {2, 5, 6},
        {4, 6, 7}, {1, 7, 8}, {3, 8, 9}, {2, 9, 10}, {4, 10, 11},
        {2, 11, 12}, {1, 12, 13}, {4, 13, 14}, {3, 14, 15}, {1, 15, 16},
        {4, 16, 17}, {3, 17, 18}, {1, 18, 19}, {3, 19, 20}, {1, 20, 22},
        {3, 22, 26}
    };

    return {
        {"Round Robin (Q=4)", procesos, lineaRR},
        {"SRTF", procesos, lineaSRTF},
        {"CFS simplificado", procesos, lineaCFS}
    };
}

}  // namespace

int main(int argc, char* argv[]) {
    bool forzarDemo = false;
    bool animar = false;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--demo") {
            forzarDemo = true;
        } else if (arg == "--animar") {
            animar = true;
        }
    }

    vector<ResultadoPlanificador> resultados;
    if (!forzarDemo) {
        resultados = cargarResultadosReales();
    }

    bool usandoDemo = resultados.empty();
    if (usandoDemo) {
        cout << "[Modo demo] No se encontraron CSV en salida/ (o se usó --demo).\n"
             << "Ejecuta primero ./planificador para visualizar tus resultados reales.\n";
        resultados = construirDemo();
    } else {
        cout << "[Modo real] Cargados " << resultados.size()
             << " planificador(es) desde salida/.\n";
    }

    for (const ResultadoPlanificador& r : resultados) {
        mostrarReporteCompleto(r.nombre, r.procesos, r.linea);
        if (animar) {
            mostrarGanttAnimado(r.linea, r.procesos, 120);
        }
    }

    if (resultados.size() > 1) {
        mostrarComparativa(resultados);
    }

    if (usandoDemo) {
        vector<Proceso> procesosHuecos = {
            {101, "systemd-journald", 2, 4, 0},
            {205, "firefox-esr", 9, 3, -5}
        };
        vector<Tramo> lineaHuecos = {
            {101, 2, 6},
            {205, 9, 12}
        };

        mostrarReporteCompleto("Ejemplo con huecos IDLE", procesosHuecos, lineaHuecos);
        guardarLineaDeTiempo("salida/demo_idle.csv", lineaHuecos);
    }

    return 0;
}

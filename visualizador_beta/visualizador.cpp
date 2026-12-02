#include "visualizador.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <system_error>
#include <unordered_map>
#include <vector>

using namespace std;

namespace {

const vector<string> COLORES_ANSI = {
    "\033[44;97m",  // Azul + texto blanco
    "\033[42;30m",  // Verde + texto negro
    "\033[43;30m",  // Amarillo + texto negro
    "\033[45;97m",  // Magenta + texto blanco
    "\033[46;30m",  // Cian + texto negro
    "\033[41;97m"   // Rojo + texto blanco
};

const string COLOR_IDLE = "\033[100;97m";
const string ANSI_RESET = "\033[0m";
const string ANSI_BOLD  = "\033[1m";

struct SegmentoVisual {
    int pid;       // -1 indica CPU ociosa (IDLE)
    int inicio;
    int fin;
};

struct MetricasProceso {
    int inicio = 0;
    int fin = 0;
    int cpuRecibida = 0;
    bool ejecutado = false;
};

string truncarTexto(const string& texto, size_t maxLen) {
    if (texto.size() <= maxLen) return texto;
    if (maxLen <= 3) return texto.substr(0, maxLen);
    return texto.substr(0, maxLen - 3) + "...";
}

vector<SegmentoVisual> construirSegmentos(const vector<Tramo>& linea,
                                          int& tiempoOcupado,
                                          int& tiempoOcioso,
                                          int& cambiosContexto) {
    vector<SegmentoVisual> segmentos;
    tiempoOcupado = 0;
    tiempoOcioso = 0;
    cambiosContexto = 0;

    int tiempoActual = 0;
    int ultimoPid = -1;
    bool huboProceso = false;

    for (const Tramo& t : linea) {
        if (t.fin <= t.inicio) continue;

        if (t.inicio > tiempoActual) {
            segmentos.push_back({-1, tiempoActual, t.inicio});
            tiempoOcioso += (t.inicio - tiempoActual);
        }

        if (huboProceso && (t.pid != ultimoPid || t.inicio > tiempoActual)) {
            cambiosContexto++;
        }

        segmentos.push_back({t.pid, t.inicio, t.fin});
        tiempoOcupado += (t.fin - t.inicio);
        tiempoActual = max(tiempoActual, t.fin);
        ultimoPid = t.pid;
        huboProceso = true;
    }

    return segmentos;
}

}  // namespace

void mostrarGanttBeta(const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "==========================================================================\n"
         << "                        DIAGRAMA DE GANTT (BETA)                          \n"
         << "==========================================================================\n"
         << ANSI_RESET;

    if (linea.empty()) {
        cout << "No hay tramos registrados para visualizar.\n";
        return;
    }

    int tiempoOcupado = 0;
    int tiempoOcioso = 0;
    int cambiosContexto = 0;
    vector<SegmentoVisual> segmentos =
        construirSegmentos(linea, tiempoOcupado, tiempoOcioso, cambiosContexto);

    if (segmentos.empty()) {
        cout << "No hay tramos válidos (fin > inicio) para visualizar.\n";
        return;
    }

    cout << "\n[Traza compacta]\n";
    for (const SegmentoVisual& seg : segmentos) {
        if (seg.pid == -1) {
            cout << "[IDLE:" << seg.inicio << "-" << seg.fin << "]";
        } else {
            cout << "[" << seg.pid << ":" << seg.inicio << "-" << seg.fin << "]";
        }
    }
    cout << "\n";

    cout << "\n[Línea de tiempo visual]\n";
    unordered_map<int, size_t> colorPorPid;
    size_t siguienteColor = 0;
    const size_t bloquesPorFila = 5;

    for (size_t i = 0; i < segmentos.size(); ++i) {
        const SegmentoVisual& seg = segmentos[i];
        string color = COLOR_IDLE;
        string etiqueta = "IDLE";

        if (seg.pid != -1) {
            auto it = colorPorPid.find(seg.pid);
            if (it == colorPorPid.end()) {
                colorPorPid[seg.pid] = siguienteColor;
                siguienteColor = (siguienteColor + 1) % COLORES_ANSI.size();
            }
            color = COLORES_ANSI[colorPorPid[seg.pid]];
            etiqueta = "P" + to_string(seg.pid);
        }

        cout << color << " " << etiqueta << " (" << seg.inicio << "->" << seg.fin << ") "
             << ANSI_RESET << " ";

        if ((i + 1) % bloquesPorFila == 0 && (i + 1) < segmentos.size()) {
            cout << "\n";
        }
    }
    cout << "\n";

    int tiempoTotal = segmentos.back().fin;
    double usoCpu = (tiempoTotal > 0)
                        ? (static_cast<double>(tiempoOcupado) * 100.0 / tiempoTotal)
                        : 0.0;

    cout << "\n--------------------------------------------------------------------------\n";
    cout << fixed << setprecision(2);
    cout << "Tiempo total: " << tiempoTotal
         << " | CPU activa: " << tiempoOcupado
         << " | IDLE: " << tiempoOcioso
         << " | Uso CPU: " << usoCpu << "%"
         << " | Cambios de contexto: " << cambiosContexto << "\n";
}

void mostrarTablaBeta(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "==========================================================================================\n"
         << "                           TABLA DE TIEMPOS Y MÉTRICAS (BETA)                             \n"
         << "==========================================================================================\n"
         << ANSI_RESET;

    if (procesos.empty()) {
        cout << "No hay procesos para mostrar en la tabla.\n";
        return;
    }

    unordered_map<int, MetricasProceso> metricas;
    for (const Tramo& t : linea) {
        if (t.fin <= t.inicio) continue;

        auto it = metricas.find(t.pid);
        if (it == metricas.end()) {
            metricas[t.pid] = {t.inicio, t.fin, t.fin - t.inicio, true};
        } else {
            it->second.inicio = min(it->second.inicio, t.inicio);
            it->second.fin = max(it->second.fin, t.fin);
            it->second.cpuRecibida += (t.fin - t.inicio);
        }
    }

    cout << left
         << setw(8)  << "PID"
         << setw(18) << "Nombre"
         << setw(9)  << "Llegada"
         << setw(8)  << "Rafaga"
         << setw(7)  << "Prio"
         << setw(8)  << "Inicio"
         << setw(8)  << "Fin"
         << setw(8)  << "Espera"
         << setw(9)  << "Retorno"
         << setw(7)  << "Resp." << "\n";
    cout << string(90, '-') << "\n";

    double sumaEspera = 0.0;
    double sumaRetorno = 0.0;
    double sumaRespuesta = 0.0;
    int procesados = 0;

    for (const Proceso& p : procesos) {
        auto it = metricas.find(p.pid);

        cout << left
             << setw(8)  << p.pid
             << setw(18) << truncarTexto(p.nombre, 16)
             << setw(9)  << p.llegada
             << setw(8)  << p.rafaga
             << setw(7)  << p.prioridad;

        if (it != metricas.end() && it->second.ejecutado) {
            const MetricasProceso& m = it->second;
            int retorno = m.fin - p.llegada;
            int espera = retorno - p.rafaga;
            int respuesta = m.inicio - p.llegada;

            sumaEspera += espera;
            sumaRetorno += retorno;
            sumaRespuesta += respuesta;
            procesados++;

            cout << setw(8) << m.inicio
                 << setw(8) << m.fin
                 << setw(8) << espera
                 << setw(9) << retorno
                 << setw(7) << respuesta << "\n";
        } else {
            cout << setw(8) << "-"
                 << setw(8) << "-"
                 << setw(8) << "-"
                 << setw(9) << "-"
                 << setw(7) << "-" << "\n";
        }
    }

    cout << string(90, '-') << "\n";

    if (procesados == 0) {
        cout << "Ningún proceso fue ejecutado en la línea de tiempo.\n";
        return;
    }

    cout << fixed << setprecision(2);
    cout << "Procesos atendidos          : " << procesados << " / " << procesos.size() << "\n";
    cout << ANSI_BOLD
         << ">> Tiempo de espera promedio : " << (sumaEspera / procesados) << "\n"
         << ANSI_RESET;
    cout << ">> Tiempo de retorno promedio: " << (sumaRetorno / procesados) << "\n";
    cout << ">> Tiempo de resp. promedio  : " << (sumaRespuesta / procesados) << "\n";
    cout << "==========================================================================================\n";
}

void guardarLineaDeTiempoBeta(const string& ruta, const vector<Tramo>& linea) {
    filesystem::path pathSalida(ruta);
    if (!pathSalida.parent_path().empty()) {
        error_code ec;
        filesystem::create_directories(pathSalida.parent_path(), ec);
    }

    ofstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo crear " << ruta << "\n";
        return;
    }

    archivo << "pid,inicio,fin\n";
    for (const Tramo& t : linea) {
        archivo << t.pid << ',' << t.inicio << ',' << t.fin << '\n';
    }

    if (!archivo.good()) {
        cout << "Ocurrió un error al escribir en " << ruta << "\n";
        return;
    }

    cout << "Línea de tiempo guardada en: " << ruta << "\n";
}

/* ============================================================================

#include <chrono>
#include <thread>

// --- ALPHA 1: Prototipo básico v0.1 (solo texto plano) ---
void mostrarGanttAlphaSimple(const vector<Tramo>& linea) {
    for (const Tramo& t : linea) {
        cout << "[" << t.pid << ":" << t.inicio << "-" << t.fin << "]";
    }
    cout << "\n";
}

// --- ALPHA 2: Animación en vivo tick a tick ---
void mostrarGanttAnimado(const vector<Tramo>& linea, int delayMs = 250) {
    if (linea.empty()) return;

    int tiempoActual = 0;
    cout << "\n[Simulación en vivo - ALPHA]\n";
    for (const Tramo& t : linea) {
        if (t.fin <= t.inicio) continue;

        while (tiempoActual < t.inicio) {
            cout << "t=" << setw(3) << tiempoActual << " -> [IDLE]\n" << flush;
            this_thread::sleep_for(chrono::milliseconds(delayMs));
            tiempoActual++;
        }

        while (tiempoActual < t.fin) {
            cout << "t=" << setw(3) << tiempoActual << " -> [PID " << t.pid << "]\n" << flush;
            this_thread::sleep_for(chrono::milliseconds(delayMs));
            tiempoActual++;
        }
    }
}

// --- ALPHA 3: Gantt proporcional con regla numérica inferior ---
void mostrarGanttProporcional(const vector<Tramo>& linea) {
    if (linea.empty()) return;

    int ocupado = 0, ocioso = 0, cambios = 0;
    vector<SegmentoVisual> segmentos = construirSegmentos(linea, ocupado, ocioso, cambios);

    string borde;
    string contenido;
    string regla = "0";

    for (const SegmentoVisual& seg : segmentos) {
        int duracion = seg.fin - seg.inicio;
        string label = (seg.pid == -1) ? "IDLE" : ("P" + to_string(seg.pid));
        size_t ancho = max(label.size() + 2, static_cast<size_t>(duracion * 2));

        borde += "+" + string(ancho, '-');
        size_t padIzq = (ancho - label.size()) / 2;
        size_t padDer = ancho - label.size() - padIzq;
        contenido += "|" + string(padIzq, ' ') + label + string(padDer, ' ');

        string finStr = to_string(seg.fin);
        size_t espacios = (ancho + 1 > finStr.size()) ? (ancho + 1 - finStr.size()) : 1;
        regla += string(espacios, ' ') + finStr;
    }

    borde += "+";
    contenido += "|";

    cout << "\n[Gantt Proporcional - ALPHA]\n";
    cout << borde << "\n" << contenido << "\n" << borde << "\n" << regla << "\n";
}

// --- ALPHA 4: Guardar reporte completo (cantidad, procesos, ráfagas y traza) ---
void guardarResumenCompleto(const string& ruta,
                            const string& nombrePlanificador,
                            const vector<Proceso>& procesos,
                            const vector<Tramo>& linea) {
    ofstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo crear " << ruta << "\n";
        return;
    }

    unordered_map<int, MetricasProceso> metricas;
    for (const Tramo& t : linea) {
        if (t.fin <= t.inicio) continue;
        auto it = metricas.find(t.pid);
        if (it == metricas.end()) {
            metricas[t.pid] = {t.inicio, t.fin, t.fin - t.inicio, true};
        } else {
            it->second.inicio = min(it->second.inicio, t.inicio);
            it->second.fin = max(it->second.fin, t.fin);
            it->second.cpuRecibida += (t.fin - t.inicio);
        }
    }

    archivo << "Planificador: " << nombrePlanificador << "\n";
    archivo << "Cantidad de procesos: " << procesos.size() << "\n\n";
    archivo << "pid,nombre,llegada,rafaga,prioridad,inicio,fin,espera,retorno,respuesta\n";

    double sumaEspera = 0.0;
    double sumaRetorno = 0.0;
    int procesados = 0;

    for (const Proceso& p : procesos) {
        auto it = metricas.find(p.pid);
        if (it != metricas.end() && it->second.ejecutado) {
            int retorno = it->second.fin - p.llegada;
            int espera = retorno - p.rafaga;
            int respuesta = it->second.inicio - p.llegada;
            sumaEspera += espera;
            sumaRetorno += retorno;
            procesados++;

            archivo << p.pid << ',' << p.nombre << ',' << p.llegada << ','
                    << p.rafaga << ',' << p.prioridad << ','
                    << it->second.inicio << ',' << it->second.fin << ','
                    << espera << ',' << retorno << ',' << respuesta << '\n';
        }
    }

    archivo << fixed << setprecision(2);
    if (procesados > 0) {
        archivo << "\nEspera promedio: " << (sumaEspera / procesados) << "\n";
        archivo << "Retorno promedio: " << (sumaRetorno / procesados) << "\n";
    }

    archivo << "\nTraza de ejecucion (pid:inicio-fin):\n";
    for (const Tramo& t : linea) {
        archivo << "[" << t.pid << ":" << t.inicio << "-" << t.fin << "]";
    }
    archivo << "\n";
}

// --- ALPHA 5: Tabla comparativa entre los 4 planificadores ---
struct ResumenComparativo {
    string nombre;
    size_t cantidadProcesos;
    double esperaPromedio;
    double retornoPromedio;
};

void mostrarTablaComparativa(const vector<ResumenComparativo>& resultados) {
    if (resultados.empty()) return;

    cout << "\n================ COMPARATIVA DE PLANIFICADORES (ALPHA) ================\n";
    cout << left
         << setw(26) << "Planificador"
         << setw(12) << "Procesos"
         << setw(18) << "Espera Prom."
         << setw(18) << "Retorno Prom." << "\n";
    cout << string(74, '=') << "\n";

    cout << fixed << setprecision(2);
    size_t mejorIdx = 0;
    for (size_t i = 0; i < resultados.size(); ++i) {
        const auto& r = resultados[i];
        if (r.esperaPromedio < resultados[mejorIdx].esperaPromedio) {
            mejorIdx = i;
        }
        cout << left
             << setw(26) << r.nombre
             << setw(12) << r.cantidadProcesos
             << setw(18) << r.esperaPromedio
             << setw(18) << r.retornoPromedio << "\n";
    }
    cout << string(74, '=') << "\n";
    cout << "Menor espera promedio: " << resultados[mejorIdx].nombre << "\n";
}

============================================================================ */

#include "visualizador.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

namespace visualizador {

namespace {

const vector<string> COLORES_ANSI = {
    "\033[44;97m",   // Azul
    "\033[42;30m",   // Verde
    "\033[43;30m",   // Amarillo
    "\033[45;97m",   // Magenta
    "\033[46;30m",   // Cian
    "\033[41;97m",   // Rojo
    "\033[104;30m",  // Azul claro
    "\033[102;30m"   // Verde claro
};

const vector<string> COLORES_TEXTO = {
    "\033[94m",  // Azul
    "\033[92m",  // Verde
    "\033[93m",  // Amarillo
    "\033[95m",  // Magenta
    "\033[96m",  // Cian
    "\033[91m",  // Rojo
    "\033[34m",  // Azul oscuro
    "\033[32m"   // Verde oscuro
};

const string COLOR_IDLE_ANSI = "\033[100;97m";
const string ANSI_RESET      = "\033[0m";
const string ANSI_BOLD       = "\033[1m";
const string ANSI_DIM        = "\033[2m";

struct SegmentoVisual {
    int pid;  // -1 representa CPU ociosa (IDLE)
    int inicio;
    int fin;
};

struct MetricaInterna {
    int inicio = 0;
    int fin = 0;
    int cpuRecibida = 0;
    bool ejecutado = false;
};

struct FilaMetrica {
    Proceso proceso;
    int inicio = 0;
    int fin = 0;
    int espera = 0;
    int retorno = 0;
    int respuesta = 0;
    bool ejecutado = false;
};

string quitarCR(string s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    return s;
}

string truncarTexto(const string& texto, size_t maxLen) {
    if (texto.size() <= maxLen) return texto;
    if (maxLen <= 3) return texto.substr(0, maxLen);
    return texto.substr(0, maxLen - 3) + "...";
}

void asegurarDirectorio(const string& ruta) {
    filesystem::path p(ruta);
    if (!p.parent_path().empty()) {
        error_code ec;
        filesystem::create_directories(p.parent_path(), ec);
    }
}

unordered_map<int, string> mapearNombres(const vector<Proceso>& procesos) {
    unordered_map<int, string> nombres;
    for (const Proceso& p : procesos) {
        nombres[p.pid] = p.nombre;
    }
    return nombres;
}

unordered_map<int, size_t> asignarColores(const vector<SegmentoVisual>& segmentos) {
    unordered_map<int, size_t> colores;
    size_t idx = 0;
    for (const SegmentoVisual& seg : segmentos) {
        if (seg.pid == -1) continue;
        if (colores.find(seg.pid) == colores.end()) {
            colores[seg.pid] = idx;
            idx = (idx + 1) % COLORES_ANSI.size();
        }
    }
    return colores;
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

vector<FilaMetrica> calcularFilasMetricas(const vector<Proceso>& procesos,
                                          const vector<Tramo>& linea) {
    unordered_map<int, MetricaInterna> porPid;
    for (const Tramo& t : linea) {
        if (t.fin <= t.inicio) continue;

        auto it = porPid.find(t.pid);
        if (it == porPid.end()) {
            porPid[t.pid] = {t.inicio, t.fin, t.fin - t.inicio, true};
        } else {
            it->second.inicio = min(it->second.inicio, t.inicio);
            it->second.fin = max(it->second.fin, t.fin);
            it->second.cpuRecibida += (t.fin - t.inicio);
        }
    }

    vector<FilaMetrica> filas;
    filas.reserve(procesos.size());

    for (const Proceso& p : procesos) {
        FilaMetrica fila;
        fila.proceso = p;

        auto it = porPid.find(p.pid);
        if (it != porPid.end() && it->second.ejecutado) {
            fila.ejecutado = true;
            fila.inicio = it->second.inicio;
            fila.fin = it->second.fin;
            fila.retorno = fila.fin - p.llegada;
            fila.espera = fila.retorno - p.rafaga;
            fila.respuesta = fila.inicio - p.llegada;
        }
        filas.push_back(fila);
    }

    return filas;
}

void imprimirGanttEscala(const vector<SegmentoVisual>& segmentos,
                         const unordered_map<int, size_t>& colores) {
    constexpr size_t MAX_ANCHO_FILA = 78;

    size_t idx = 0;
    while (idx < segmentos.size()) {
        vector<SegmentoVisual> filaSegs;
        vector<size_t> anchos;
        size_t anchoAcumulado = 1;

        while (idx < segmentos.size()) {
            const SegmentoVisual& seg = segmentos[idx];
            int duracion = seg.fin - seg.inicio;
            string etiqueta = (seg.pid == -1) ? "IDLE" : ("P" + to_string(seg.pid));
            size_t anchoProp = min<size_t>(static_cast<size_t>(duracion) * 2, 16);
            size_t ancho = max(etiqueta.size() + 2, anchoProp);

            if (!filaSegs.empty() && anchoAcumulado + ancho + 1 > MAX_ANCHO_FILA) {
                break;
            }

            filaSegs.push_back(seg);
            anchos.push_back(ancho);
            anchoAcumulado += ancho + 1;
            idx++;
        }

        string borde;
        string contenido;
        string regla = to_string(filaSegs.front().inicio);

        for (size_t j = 0; j < filaSegs.size(); ++j) {
            const SegmentoVisual& seg = filaSegs[j];
            size_t ancho = anchos[j];
            string etiqueta = (seg.pid == -1) ? "IDLE" : ("P" + to_string(seg.pid));
            string color = (seg.pid == -1)
                               ? COLOR_IDLE_ANSI
                               : COLORES_ANSI[colores.at(seg.pid)];

            borde += "+" + string(ancho, '-');

            size_t padIzq = (ancho - etiqueta.size()) / 2;
            size_t padDer = ancho - etiqueta.size() - padIzq;
            contenido += "|" + color + string(padIzq, ' ') + etiqueta
                       + string(padDer, ' ') + ANSI_RESET;

            string finStr = to_string(seg.fin);
            size_t posicionObjetivo = borde.size();
            if (regla.size() + finStr.size() <= posicionObjetivo + 1) {
                size_t espacios = (posicionObjetivo + 1) - regla.size() - finStr.size();
                regla += string(espacios, ' ') + finStr;
            } else {
                regla += " " + finStr;
            }
        }

        borde += "+";
        contenido += "|";

        cout << borde << "\n"
             << contenido << "\n"
             << borde << "\n"
             << ANSI_DIM << regla << ANSI_RESET << "\n";
    }
}

void imprimirLeyenda(const vector<SegmentoVisual>& segmentos,
                     const unordered_map<int, size_t>& colores,
                     const unordered_map<int, string>& nombres) {
    vector<int> pidsOrdenados;
    unordered_map<int, bool> vistos;
    for (const SegmentoVisual& seg : segmentos) {
        if (seg.pid == -1 || vistos[seg.pid]) continue;
        vistos[seg.pid] = true;
        pidsOrdenados.push_back(seg.pid);
    }

    if (pidsOrdenados.empty()) return;

    cout << "\nLeyenda de procesos:\n";
    for (size_t i = 0; i < pidsOrdenados.size(); ++i) {
        int pid = pidsOrdenados[i];
        string color = COLORES_ANSI[colores.at(pid)];
        auto itNombre = nombres.find(pid);
        string etiqueta = "P" + to_string(pid);
        if (itNombre != nombres.end() && !itNombre->second.empty()) {
            etiqueta += " (" + truncarTexto(itNombre->second, 14) + ")";
        }

        cout << "  " << color << "  " << ANSI_RESET << " " << left << setw(22) << etiqueta;
        if ((i + 1) % 3 == 0 && (i + 1) < pidsOrdenados.size()) {
            cout << "\n";
        }
    }

    bool hayIdle = any_of(segmentos.begin(), segmentos.end(),
                          [](const SegmentoVisual& s) { return s.pid == -1; });
    if (hayIdle) {
        if (pidsOrdenados.size() % 3 == 0) cout << "\n";
        cout << "  " << COLOR_IDLE_ANSI << "  " << ANSI_RESET << " IDLE (CPU libre)";
    }
    cout << "\n";
}

void imprimirOrdenAtencion(const vector<SegmentoVisual>& segmentos) {
    cout << "\nOrden de atención:\n  ";
    size_t anchoLinea = 2;
    for (size_t i = 0; i < segmentos.size(); ++i) {
        const SegmentoVisual& seg = segmentos[i];
        string item = (seg.pid == -1 ? "IDLE" : ("P" + to_string(seg.pid)))
                    + "[" + to_string(seg.inicio) + "-" + to_string(seg.fin) + "]";
        string sep = (i + 1 < segmentos.size()) ? " -> " : "";

        if (anchoLinea + item.size() + sep.size() > 78 && anchoLinea > 2) {
            cout << "\n  ";
            anchoLinea = 2;
        }
        cout << item << sep;
        anchoLinea += item.size() + sep.size();
    }
    cout << "\n";
}

}  // namespace

ResumenEjecucion calcularResumen(const string& planificador,
                                 const vector<Proceso>& procesos,
                                 const vector<Tramo>& linea) {
    ResumenEjecucion res;
    res.planificador = planificador;
    res.totalProcesos = procesos.size();

    vector<SegmentoVisual> segmentos =
        construirSegmentos(linea, res.tiempoCpu, res.tiempoIdle, res.cambiosContexto);
    if (!segmentos.empty()) {
        res.tiempoTotal = segmentos.back().fin;
    }

    if (res.tiempoTotal > 0) {
        res.usoCpu = static_cast<double>(res.tiempoCpu) * 100.0 / res.tiempoTotal;
    }

    vector<FilaMetrica> filas = calcularFilasMetricas(procesos, linea);
    double sumaEspera = 0.0;
    double sumaRetorno = 0.0;
    double sumaRespuesta = 0.0;
    int minEspera = numeric_limits<int>::max();
    int maxEspera = numeric_limits<int>::min();

    for (const FilaMetrica& f : filas) {
        if (!f.ejecutado) continue;
        res.procesosAtendidos++;
        sumaEspera += f.espera;
        sumaRetorno += f.retorno;
        sumaRespuesta += f.respuesta;
        minEspera = min(minEspera, f.espera);
        maxEspera = max(maxEspera, f.espera);
    }

    if (res.procesosAtendidos > 0) {
        double n = static_cast<double>(res.procesosAtendidos);
        res.esperaPromedio = sumaEspera / n;
        res.retornoPromedio = sumaRetorno / n;
        res.respuestaPromedio = sumaRespuesta / n;
        res.esperaMinima = minEspera;
        res.esperaMaxima = maxEspera;
        if (res.tiempoTotal > 0) {
            res.throughput = n / static_cast<double>(res.tiempoTotal);
        }
    }

    return res;
}

void mostrarGantt(const vector<Tramo>& linea) {
    mostrarGantt({}, linea);
}

void mostrarGantt(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "+----------------------------------------------------------------------------+\n"
         << "|                             DIAGRAMA DE GANTT                              |\n"
         << "+----------------------------------------------------------------------------+\n"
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

    unordered_map<int, size_t> colores = asignarColores(segmentos);
    unordered_map<int, string> nombres = mapearNombres(procesos);

    cout << "\n";
    imprimirGanttEscala(segmentos, colores);
    imprimirLeyenda(segmentos, colores, nombres);
    imprimirOrdenAtencion(segmentos);

    int tiempoTotal = segmentos.back().fin;
    double usoCpu = (tiempoTotal > 0)
                        ? (static_cast<double>(tiempoOcupado) * 100.0 / tiempoTotal)
                        : 0.0;

    cout << "\n------------------------------------------------------------------------------\n";
    cout << fixed << setprecision(2);
    cout << "Resumen CPU -> Total: " << tiempoTotal << " ticks"
         << " | Activa: " << tiempoOcupado
         << " | IDLE: " << tiempoOcioso
         << " | Uso: " << usoCpu << "%"
         << " | Cambios: " << cambiosContexto << "\n";
}

void mostrarMapaProcesos(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "+----------------------------------------------------------------------------+\n"
         << "|                       ACTIVIDAD POR PROCESO EN EL TIEMPO                   |\n"
         << "+----------------------------------------------------------------------------+\n"
         << ANSI_RESET;

    if (procesos.empty() || linea.empty()) {
        cout << "No hay datos suficientes para dibujar el mapa por proceso.\n";
        return;
    }

    int ocupado = 0;
    int ocioso = 0;
    int cambios = 0;
    vector<SegmentoVisual> segmentos = construirSegmentos(linea, ocupado, ocioso, cambios);
    if (segmentos.empty()) return;

    int tiempoTotal = segmentos.back().fin;
    if (tiempoTotal <= 0) return;

    unordered_map<int, size_t> colores = asignarColores(segmentos);
    vector<FilaMetrica> filas = calcularFilasMetricas(procesos, linea);

    constexpr int MAX_COLS = 50;
    int escala = max(1, (tiempoTotal + MAX_COLS - 1) / MAX_COLS);
    int cols = (tiempoTotal + escala - 1) / escala;

    if (escala > 1) {
        cout << ANSI_DIM << "(Escala automática: cada columna = " << escala
             << " ticks, total = " << tiempoTotal << " ticks)\n" << ANSI_RESET;
    }

    // Construir regla numérica superior alineada con las columnas del mapa.
    string regla(static_cast<size_t>(cols), ' ');
    int pasoEtiqueta = (cols <= 25) ? 5 : 10;
    for (int c = 0; c < cols; c += pasoEtiqueta) {
        string num = to_string(c * escala);
        if (static_cast<size_t>(c) + num.size() <= regla.size()) {
            for (size_t k = 0; k < num.size(); ++k) {
                regla[static_cast<size_t>(c) + k] = num[k];
            }
        }
    }
    string finLabel = to_string(tiempoTotal);
    if (static_cast<size_t>(cols) >= finLabel.size()) {
        size_t posFin = static_cast<size_t>(cols) - finLabel.size();
        bool choca = false;
        for (size_t k = posFin; k < regla.size(); ++k) {
            if (regla[k] != ' ') choca = true;
        }
        if (!choca) {
            for (size_t k = 0; k < finLabel.size(); ++k) {
                regla[posFin + k] = finLabel[k];
            }
        }
    }

    cout << left << setw(19) << "Proceso" << "|" << ANSI_DIM << regla << ANSI_RESET << "|\n";
    cout << string(19, '-') << "+" << string(static_cast<size_t>(cols), '-') << "+\n";

    for (const FilaMetrica& f : filas) {
        string etiqueta = "P" + to_string(f.proceso.pid) + " " + truncarTexto(f.proceso.nombre, 11);
        cout << left << setw(19) << truncarTexto(etiqueta, 18) << "|";

        if (!f.ejecutado) {
            cout << left << setw(cols) << " (no ejecutado)" << "|\n";
            continue;
        }

        string colorProc = COLORES_TEXTO[colores.at(f.proceso.pid) % COLORES_TEXTO.size()];

        for (int c = 0; c < cols; ++c) {
            int tIni = c * escala;
            int tFin = min(tiempoTotal, (c + 1) * escala);

            bool ejecutando = false;
            for (const Tramo& t : linea) {
                if (t.pid == f.proceso.pid && t.inicio < tFin && t.fin > tIni) {
                    ejecutando = true;
                    break;
                }
            }

            if (ejecutando) {
                cout << colorProc << ANSI_BOLD << "#" << ANSI_RESET;
            } else if (f.proceso.llegada < tFin && f.fin > tIni) {
                cout << ANSI_DIM << "." << ANSI_RESET;
            } else {
                cout << " ";
            }
        }

        cout << "| Esp:" << right << setw(3) << f.espera
             << " Fin:" << setw(3) << f.fin << "\n";
    }

    cout << string(19, '-') << "+" << string(static_cast<size_t>(cols), '-') << "+\n";
    cout << "Referencia: " << ANSI_BOLD << "#" << ANSI_RESET << " Ejecutando en CPU   "
         << ANSI_DIM << "." << ANSI_RESET << " Esperando en cola   (espacio) Fuera del sistema\n";
}

void mostrarTablaMetricas(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "+----------------------------------------------------------------------------------------+\n"
         << "|                              TABLA DE TIEMPOS Y MÉTRICAS                               |\n"
         << "+----------------------------------------------------------------------------------------+\n"
         << ANSI_RESET;

    if (procesos.empty()) {
        cout << "No hay procesos para mostrar en la tabla.\n";
        return;
    }

    vector<FilaMetrica> filas = calcularFilasMetricas(procesos, linea);
    ResumenEjecucion res = calcularResumen("", procesos, linea);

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

    for (const FilaMetrica& f : filas) {
        cout << left
             << setw(8)  << f.proceso.pid
             << setw(18) << truncarTexto(f.proceso.nombre, 16)
             << setw(9)  << f.proceso.llegada
             << setw(8)  << f.proceso.rafaga
             << setw(7)  << f.proceso.prioridad;

        if (f.ejecutado) {
            cout << setw(8) << f.inicio
                 << setw(8) << f.fin
                 << setw(8) << f.espera
                 << setw(9) << f.retorno
                 << setw(7) << f.respuesta << "\n";
        } else {
            cout << setw(8) << "-"
                 << setw(8) << "-"
                 << setw(8) << "-"
                 << setw(9) << "-"
                 << setw(7) << "-" << "\n";
        }
    }

    cout << string(90, '-') << "\n";

    if (res.procesosAtendidos == 0) {
        cout << "Ningún proceso fue ejecutado en la línea de tiempo.\n";
        return;
    }

    cout << fixed << setprecision(2);
    cout << "Procesos atendidos          : " << res.procesosAtendidos
         << " / " << res.totalProcesos
         << "  (Throughput: " << res.throughput << " proc/tick)\n";
    cout << ANSI_BOLD
         << ">> Tiempo de espera promedio : " << res.esperaPromedio << " ticks"
         << ANSI_RESET
         << "  (min: " << res.esperaMinima << ", max: " << res.esperaMaxima << ")\n";
    cout << ">> Tiempo de retorno promedio: " << res.retornoPromedio << " ticks\n";
    cout << ">> Tiempo de resp. promedio  : " << res.respuestaPromedio << " ticks\n";
    cout << "==========================================================================================\n";
}

void mostrarReporteCompleto(const string& titulo,
                            const vector<Proceso>& procesos,
                            const vector<Tramo>& linea) {
    cout << "\n" << ANSI_BOLD
         << "##########################################################################################\n"
         << "  PLANIFICADOR: " << titulo << "\n"
         << "##########################################################################################\n"
         << ANSI_RESET;

    mostrarGantt(procesos, linea);
    mostrarMapaProcesos(procesos, linea);
    mostrarTablaMetricas(procesos, linea);
}

void mostrarGanttAnimado(const vector<Tramo>& linea,
                         const vector<Proceso>& procesos,
                         int delayMs) {
    if (linea.empty()) {
        cout << "No hay tramos para animar.\n";
        return;
    }

    int ocupado = 0;
    int ocioso = 0;
    int cambios = 0;
    vector<SegmentoVisual> segmentos = construirSegmentos(linea, ocupado, ocioso, cambios);
    if (segmentos.empty()) return;

    unordered_map<int, size_t> colores = asignarColores(segmentos);
    unordered_map<int, string> nombres = mapearNombres(procesos);
    int tiempoTotal = segmentos.back().fin;
    int pausa = max(0, delayMs);

    cout << "\n" << ANSI_BOLD << "[Simulación paso a paso en vivo]" << ANSI_RESET << "\n";

    for (const SegmentoVisual& seg : segmentos) {
        string color = (seg.pid == -1) ? COLOR_IDLE_ANSI : COLORES_ANSI[colores.at(seg.pid)];
        string etiqueta = (seg.pid == -1) ? "IDLE" : ("P" + to_string(seg.pid));
        string nombre = (seg.pid == -1)
                            ? "CPU libre"
                            : (nombres.count(seg.pid) ? truncarTexto(nombres[seg.pid], 18) : "");

        for (int t = seg.inicio; t < seg.fin; ++t) {
            int progreso = (tiempoTotal > 0) ? ((t + 1) * 20 / tiempoTotal) : 20;
            cout << "t=" << right << setw(3) << t << " "
                 << "[" << string(static_cast<size_t>(progreso), '#')
                 << string(static_cast<size_t>(20 - progreso), '.') << "] "
                 << color << " " << left << setw(6) << etiqueta << " " << ANSI_RESET;
            if (!nombre.empty()) {
                cout << " " << nombre;
            }
            cout << "\n" << flush;

            if (pausa > 0) {
                this_thread::sleep_for(chrono::milliseconds(pausa));
            }
        }
    }
}

void mostrarComparativa(const vector<ResultadoPlanificador>& resultados) {
    if (resultados.empty()) {
        cout << "No hay resultados para comparar.\n";
        return;
    }

    vector<ResumenEjecucion> resumenes;
    resumenes.reserve(resultados.size());
    for (const ResultadoPlanificador& r : resultados) {
        resumenes.push_back(calcularResumen(r.nombre, r.procesos, r.linea));
    }

    size_t mejorIdx = 0;
    double maxEspera = 0.0;
    for (size_t i = 0; i < resumenes.size(); ++i) {
        if (resumenes[i].esperaPromedio < resumenes[mejorIdx].esperaPromedio) {
            mejorIdx = i;
        }
        maxEspera = max(maxEspera, resumenes[i].esperaPromedio);
    }

    cout << "\n" << ANSI_BOLD
         << "==========================================================================================\n"
         << "                           COMPARATIVA DE PLANIFICADORES                                  \n"
         << "==========================================================================================\n"
         << ANSI_RESET;

    cout << left
         << setw(24) << "Planificador"
         << setw(10) << "Procesos"
         << setw(13) << "Espera Prom"
         << setw(14) << "Retorno Prom"
         << setw(12) << "Resp. Prom"
         << setw(10) << "Uso CPU"
         << setw(7)  << "Camb." << "\n";
    cout << string(90, '-') << "\n";

    cout << fixed << setprecision(2);
    for (size_t i = 0; i < resumenes.size(); ++i) {
        const ResumenEjecucion& r = resumenes[i];
        bool esMejor = (i == mejorIdx);
        if (esMejor) cout << ANSI_BOLD;

        ostringstream usoOss;
        usoOss << fixed << setprecision(2) << r.usoCpu << "%";

        cout << left
             << setw(24) << truncarTexto(r.planificador, 22)
             << setw(10) << r.procesosAtendidos
             << setw(13) << r.esperaPromedio
             << setw(14) << r.retornoPromedio
             << setw(12) << r.respuestaPromedio
             << setw(10) << usoOss.str()
             << setw(7)  << r.cambiosContexto << "\n";

        if (esMejor) cout << ANSI_RESET;
    }

    cout << "\nGráfico comparativo - Tiempo de Espera Promedio (menor es mejor):\n";
    constexpr int MAX_BARRA = 34;
    for (size_t i = 0; i < resumenes.size(); ++i) {
        const ResumenEjecucion& r = resumenes[i];
        int largo = (maxEspera > 0.0)
                        ? static_cast<int>(round(r.esperaPromedio * MAX_BARRA / maxEspera))
                        : 0;
        largo = max(1, largo);
        string color = (i == mejorIdx) ? "\033[42;30m" : "\033[44;97m";

        cout << "  " << left << setw(22) << truncarTexto(r.planificador, 20) << " "
             << color << string(static_cast<size_t>(largo), ' ') << ANSI_RESET
             << " " << r.esperaPromedio << " ticks";
        if (i == mejorIdx) {
            cout << "  <<< MEJOR";
        }
        cout << "\n";
    }
    cout << "==========================================================================================\n";
}

vector<Proceso> leerProcesosSalida(const string& ruta) {
    vector<Proceso> procesos;
    ifstream archivo(ruta);
    if (!archivo) return procesos;

    string linea;
    getline(archivo, linea);  // cabecera

    while (getline(archivo, linea)) {
        linea = quitarCR(linea);
        if (linea.empty()) continue;

        stringstream ss(linea);
        string pid, nombre, llegada, rafaga, prioridad;
        getline(ss, pid, ',');
        getline(ss, nombre, ',');
        getline(ss, llegada, ',');
        getline(ss, rafaga, ',');
        getline(ss, prioridad, ',');

        try {
            Proceso p;
            p.pid = stoi(pid);
            p.nombre = nombre;
            p.llegada = stoi(llegada);
            p.rafaga = stoi(rafaga);
            p.prioridad = stoi(prioridad);
            if (p.rafaga >= 1) {
                procesos.push_back(p);
            }
        } catch (...) {
            continue;
        }
    }

    return procesos;
}

vector<Tramo> leerLineaDeTiempoSalida(const string& ruta) {
    vector<Tramo> linea;
    ifstream archivo(ruta);
    if (!archivo) return linea;

    string fila;
    getline(archivo, fila);  // cabecera

    while (getline(archivo, fila)) {
        fila = quitarCR(fila);
        if (fila.empty()) continue;

        stringstream ss(fila);
        string pid, inicio, fin;
        getline(ss, pid, ',');
        getline(ss, inicio, ',');
        getline(ss, fin, ',');

        try {
            Tramo t;
            t.pid = stoi(pid);
            t.inicio = stoi(inicio);
            t.fin = stoi(fin);
            if (t.fin > t.inicio) {
                linea.push_back(t);
            }
        } catch (...) {
            continue;
        }
    }

    return linea;
}

void guardarLineaDeTiempo(const string& ruta, const vector<Tramo>& linea) {
    asegurarDirectorio(ruta);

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

}  // namespace visualizador

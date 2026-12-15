#include "reporte.h"

#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

struct MetricaProceso {
    int pid;
    string nombre;
    int llegada;
    int rafaga;
    int fin;
    int espera;
    int retorno;
    int respuesta;
};

struct ResumenMetricas {
    vector<MetricaProceso> lista;
    double promedioEspera = 0.0;
    double promedioRetorno = 0.0;
    double promedioRespuesta = 0.0;
};

static ResumenMetricas calcularMetricas(const vector<Proceso>& procesos,
                                        const vector<Tramo>& linea) {
    ResumenMetricas resumen;
    if (procesos.empty() || linea.empty()) return resumen;

    long long sumaEspera = 0;
    long long sumaRetorno = 0;
    long long sumaRespuesta = 0;

    for (const Proceso& p : procesos) {
        int inicio = -1;
        int fin = 0;
        for (const Tramo& t : linea) {
            if (t.pid != p.pid) continue;
            if (inicio == -1 || t.inicio < inicio) inicio = t.inicio;
            if (t.fin > fin) fin = t.fin;
        }
        if (inicio == -1) continue;

        int respuesta = inicio - p.llegada;
        int retorno = fin - p.llegada;
        int espera = retorno - p.rafaga;

        resumen.lista.push_back({p.pid, p.nombre, p.llegada, p.rafaga, fin, espera, retorno, respuesta});
        sumaEspera += espera;
        sumaRetorno += retorno;
        sumaRespuesta += respuesta;
    }

    int conteo = static_cast<int>(resumen.lista.size());
    if (conteo > 0) {
        resumen.promedioEspera = static_cast<double>(sumaEspera) / conteo;
        resumen.promedioRetorno = static_cast<double>(sumaRetorno) / conteo;
        resumen.promedioRespuesta = static_cast<double>(sumaRespuesta) / conteo;
    }
    return resumen;
}

void mostrarGantt(const vector<Tramo>& linea) {
    if (linea.empty()) return;

    cout << "\nGantt:\n";
    for (const Tramo& t : linea) {
        cout << '[' << t.pid << ':' << t.inicio << '-' << t.fin << ']';
    }
    cout << '\n';
}

void mostrarTabla(const vector<Proceso>& procesos, const vector<Tramo>& linea) {
    ResumenMetricas resumen = calcularMetricas(procesos, linea);
    if (resumen.lista.empty()) return;

    cout << '\n'
         << left << setw(8) << "PID"
         << setw(20) << "Nombre"
         << right << setw(8) << "Llegada"
         << setw(8) << "Rafaga"
         << setw(8) << "Fin"
         << setw(8) << "Espera"
         << setw(9) << "Retorno"
         << setw(11) << "Respuesta" << '\n';
    cout << string(80, '-') << '\n';

    for (const MetricaProceso& m : resumen.lista) {
        cout << left << setw(8) << m.pid
             << setw(20) << m.nombre
             << right << setw(8) << m.llegada
             << setw(8) << m.rafaga
             << setw(8) << m.fin
             << setw(8) << m.espera
             << setw(9) << m.retorno
             << setw(11) << m.respuesta << '\n';
    }

    cout << fixed << setprecision(2);
    cout << "\nPromedio espera: " << resumen.promedioEspera << '\n';
    cout << "Promedio retorno: " << resumen.promedioRetorno << '\n';
    cout << "Promedio respuesta: " << resumen.promedioRespuesta << '\n';
}

void guardarLineaDeTiempo(const string& ruta, const vector<Tramo>& linea) {
    ofstream archivo(ruta);
    if (!archivo) {
        cout << "No se pudo crear " << ruta << "\n";
        return;
    }

    archivo << "pid,inicio,fin\n";
    for (const Tramo& t : linea) {
        archivo << t.pid << ',' << t.inicio << ',' << t.fin << '\n';
    }
}

void guardarMetricas(const string& rutaMetricas,
                     const string& rutaResumen,
                     const string& planificador,
                     int quantum,
                     const vector<Proceso>& procesos,
                     const vector<Tramo>& linea) {
    ResumenMetricas resumen = calcularMetricas(procesos, linea);
    if (resumen.lista.empty()) return;

    ofstream archivoMetricas(rutaMetricas);
    if (!archivoMetricas) {
        cout << "No se pudo crear " << rutaMetricas << "\n";
        return;
    }

    archivoMetricas << "pid,nombre,llegada,rafaga,fin,espera,retorno,respuesta\n";
    for (const MetricaProceso& m : resumen.lista) {
        archivoMetricas << m.pid << ',' << m.nombre << ',' << m.llegada << ','
                        << m.rafaga << ',' << m.fin << ',' << m.espera << ','
                        << m.retorno << ',' << m.respuesta << '\n';
    }

    ofstream archivoResumen(rutaResumen);
    if (!archivoResumen) {
        cout << "No se pudo crear " << rutaResumen << "\n";
        return;
    }

    archivoResumen << fixed << setprecision(2);
    archivoResumen << "planificador,quantum,promedio_espera,promedio_retorno,promedio_respuesta\n";
    archivoResumen << planificador << ',' << quantum << ','
                   << resumen.promedioEspera << ','
                   << resumen.promedioRetorno << ','
                   << resumen.promedioRespuesta << '\n';
}

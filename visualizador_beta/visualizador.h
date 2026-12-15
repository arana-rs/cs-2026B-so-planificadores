#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "proceso.h"

namespace visualizador {

struct ResumenEjecucion {
    std::string planificador;
    std::size_t totalProcesos = 0;
    std::size_t procesosAtendidos = 0;
    int tiempoTotal = 0;
    int tiempoCpu = 0;
    int tiempoIdle = 0;
    int cambiosContexto = 0;
    double usoCpu = 0.0;
    double throughput = 0.0;
    double esperaPromedio = 0.0;
    double retornoPromedio = 0.0;
    double respuestaPromedio = 0.0;
    int esperaMinima = 0;
    int esperaMaxima = 0;
};

struct ResultadoPlanificador {
    std::string nombre;
    std::vector<Proceso> procesos;
    std::vector<Tramo> linea;
};

// Calcula estadísticas agregadas de una ejecución.
ResumenEjecucion calcularResumen(const std::string& planificador,
                                 const std::vector<Proceso>& procesos,
                                 const std::vector<Tramo>& linea);

// Diagrama de Gantt en consola (bloques con color + escala numérica + orden de atención).
void mostrarGantt(const std::vector<Tramo>& linea);
void mostrarGantt(const std::vector<Proceso>& procesos, const std::vector<Tramo>& linea);

// Mapa visual por proceso: muestra cuándo ejecuta (#) y cuándo espera (.) cada proceso.
void mostrarMapaProcesos(const std::vector<Proceso>& procesos,
                         const std::vector<Tramo>& linea);

// Tabla detallada de métricas por proceso y resumen general.
void mostrarTablaMetricas(const std::vector<Proceso>& procesos,
                          const std::vector<Tramo>& linea);

// Muestra la vista completa de un planificador (Gantt + mapa por proceso + tabla).
void mostrarReporteCompleto(const std::string& titulo,
                            const std::vector<Proceso>& procesos,
                            const std::vector<Tramo>& linea);

// Simulación paso a paso tick a tick en consola.
void mostrarGanttAnimado(const std::vector<Tramo>& linea,
                         const std::vector<Proceso>& procesos,
                         int delayMs = 150);

// Comparativa en consola entre varios planificadores con gráfico de barras ASCII.
void mostrarComparativa(const std::vector<ResultadoPlanificador>& resultados);

// Lectura y escritura de CSV compatibles con la carpeta salida/ del proyecto.
std::vector<Proceso> leerProcesosSalida(const std::string& ruta);
std::vector<Tramo> leerLineaDeTiempoSalida(const std::string& ruta);
void guardarLineaDeTiempo(const std::string& ruta, const std::vector<Tramo>& linea);

}  // namespace visualizador

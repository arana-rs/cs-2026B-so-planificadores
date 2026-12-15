#pragma once

#include <string>
#include <vector>

#include "proceso.h"

using namespace std;

// Ejemplo: [1:0-4][2:4-9][1:9-12]
void mostrarGantt(const vector<Tramo>& linea);

// Tabla con el tiempo de espera y de retorno de cada proceso, y los promedios.
void mostrarTabla(const vector<Proceso>& procesos, const vector<Tramo>& linea);

// Formato del CSV (con cabecera): pid,inicio,fin
void guardarLineaDeTiempo(const string& ruta, const vector<Tramo>& linea);

// Guarda en CSV las métricas por proceso y el resumen (planificador, quantum y promedios).
void guardarMetricas(const string& rutaMetricas,
                     const string& rutaResumen,
                     const string& planificador,
                     int quantum,
                     const vector<Proceso>& procesos,
                     const vector<Tramo>& linea);

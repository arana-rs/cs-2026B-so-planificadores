#pragma once

#include <string>
#include <vector>

#include "proceso.h"

using namespace std;

void mostrarGanttBeta(const vector<Tramo>& linea);
void mostrarTablaBeta(const vector<Proceso>& procesos, const vector<Tramo>& linea);
void guardarLineaDeTiempoBeta(const string& ruta, const vector<Tramo>& linea);

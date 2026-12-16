#ifndef REPORTE_H
#define REPORTE_H

#include "planificadores.h"
#include "proceso.h"

void iniciar_resultado(Resultado *res, const char *algoritmo);
void agregar_tramo(Resultado *res, Proceso p, int inicio, int fin);
void calcular_metricas(Proceso procesos[], int n, Resultado *res);
void mostrar_tabla_metricas(Resultado *res);
void mostrar_resultado(Resultado *res);
void guardar_procesos_csv(const char *ruta, Proceso procesos[], int n);
void guardar_resultado_csv(const char *prefijo, Resultado *res);

#endif

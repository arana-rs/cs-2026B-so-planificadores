#ifndef PLANIFICADORES_H
#define PLANIFICADORES_H

#include "proceso.h"

#define MAX_PROCESOS 100
#define MAX_TRAMOS 2000

typedef struct {
    int pid;
    char nombre[64];
    int inicio;
    int fin;
} Tramo;

typedef struct {
    int pid;
    char nombre[64];
    int llegada;
    int rafaga;
    int inicio;
    int fin;
    int retorno;
    int espera;
    int respuesta;
} MetricaProceso;

typedef struct {
    char algoritmo[32];
    Tramo tramos[MAX_TRAMOS];
    int num_tramos;
    MetricaProceso metricas[MAX_PROCESOS];
    int num_procesos;
    double espera_promedio;
    double retorno_promedio;
    double respuesta_promedio;
} Resultado;

void planificar_fcfs(Proceso procesos[], int n, Resultado *res);
void planificar_rr(Proceso procesos[], int n, int quantum, Resultado *res);
void planificar_cfs(Proceso procesos[], int n, Resultado *res);
void planificar_sjf(Proceso procesos[], int n, Resultado *res);

#endif

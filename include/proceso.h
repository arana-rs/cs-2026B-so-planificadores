#ifndef PROCESO_H
#define PROCESO_H

typedef struct {
    int pid;
    char nombre[64];
    char estado;
    unsigned long cpu_total;
    unsigned long long start_time;
    long prioridad;
    long nice;
    int llegada;
    int rafaga;
} Proceso;

#endif

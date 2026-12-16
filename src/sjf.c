#include "planificadores.h"
#include "reporte.h"

#include <stdbool.h>

// busca el proceso listo con menor rafaga (si empatan gana el que llego antes)
int buscar_sjf(Proceso procesos[], int n, bool completado[], int tiempo) {
    int mejor = -1;

    for (int i = 0; i < n; i++) {
        if (completado[i])
            continue;

        if (procesos[i].llegada > tiempo)
            continue;

        if (mejor == -1) {
            mejor = i;
            continue;
        }

        if (procesos[i].rafaga < procesos[mejor].rafaga)
            mejor = i;
        else if (procesos[i].rafaga == procesos[mejor].rafaga &&
                 procesos[i].llegada < procesos[mejor].llegada)
            mejor = i;
    }

    return mejor;
}

// busca el menor tiempo de llegada pendiente por si la CPU queda libre
int siguiente_llegada_sjf(Proceso procesos[], int n, bool completado[]) {
    int menor = -1;

    for (int i = 0; i < n; i++) {
        if (completado[i])
            continue;

        if (menor == -1 || procesos[i].llegada < menor)
            menor = procesos[i].llegada;
    }

    return menor;
}

// ejecuta SJF no expropiativo eligiendo siempre la rafaga mas corta disponible
void planificar_sjf(Proceso procesos[], int n, Resultado *res) {
    bool completado[MAX_PROCESOS];
    int hechos = 0;
    int tiempo = 0;

    iniciar_resultado(res, "SJF");
    if (n <= 0)
        return;

    for (int i = 0; i < n; i++)
        completado[i] = false;

    while (hechos < n) {
        int idx = buscar_sjf(procesos, n, completado, tiempo);

        // si ningun proceso ha llegado todavia, adelantamos el reloj
        if (idx == -1) {
            tiempo = siguiente_llegada_sjf(procesos, n, completado);
            continue;
        }

        agregar_tramo(res, procesos[idx], tiempo, tiempo + procesos[idx].rafaga);
        tiempo += procesos[idx].rafaga;
        completado[idx] = true;
        hechos++;
    }

    calcular_metricas(procesos, n, res);
}

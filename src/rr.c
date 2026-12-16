#include "planificadores.h"
#include "reporte.h"

#include <stdbool.h>

// struct auxiliar de ayuda
typedef struct {
    int datos[MAX_PROCESOS];
    int cantidad;
} ColaRR;

// mete el indice de un proceso al final de la cola
void cola_encolar(ColaRR *cola, int idx) {
    if (cola->cantidad >= MAX_PROCESOS)
        return;

    cola->datos[cola->cantidad] = idx;
    cola->cantidad++;
}

// saca el primer elemento (indice 0) y corre los demas a la izquierda
int cola_desencolar(ColaRR *cola) {
    int primero = cola->datos[0];

    for (int i = 0; i < cola->cantidad - 1; i++)
        cola->datos[i] = cola->datos[i + 1];

    cola->cantidad--;
    return primero;
}

// encola procesos que ya llegaron hasta `tiempo` y aun no entraron
void encolar_llegadas_rr(Proceso procesos[], int n, bool encolado[],
                         ColaRR *cola, int tiempo) {
    for (int i = 0; i < n; i++) {
        if (encolado[i])
            continue;

        if (procesos[i].llegada <= tiempo) {
            cola_encolar(cola, i);
            encolado[i] = true;
        }
    }
}

// busca el menor tiempo de llegada pendiente por si la cola queda vacia
int siguiente_llegada_rr(Proceso procesos[], int n, bool encolado[]) {
    int menor = -1;

    for (int i = 0; i < n; i++) {
        if (encolado[i])
            continue;

        if (menor == -1 || procesos[i].llegada < menor)
            menor = procesos[i].llegada;
    }

    return menor;
}

// ejecuta Round Robin por turnos de hasta `quantum` ticks
void planificar_rr(Proceso procesos[], int n, int quantum, Resultado *res) {
    int restante[MAX_PROCESOS];
    bool encolado[MAX_PROCESOS];
    ColaRR cola;
    int hechos = 0;
    int tiempo = 0;

    iniciar_resultado(res, "RoundRobin");
    if (n <= 0)
        return;

    if (quantum <= 0)
        quantum = 1;

    // ColaRR::new()
    cola.cantidad = 0;

    for (int i = 0; i < n; i++) {
        restante[i] = procesos[i].rafaga;
        encolado[i] = false;
    }
    encolar_llegadas_rr(procesos, n, encolado, &cola, tiempo);

    while (hechos < n) {
        int idx;
        int ejecucion;

        // some: ColaRR; some.isEmpty()
        if (cola.cantidad == 0) {
            tiempo = siguiente_llegada_rr(procesos, n, encolado);
            encolar_llegadas_rr(procesos, n, encolado, &cola, tiempo);
            continue;
        }

        idx = cola_desencolar(&cola);
        if (restante[idx] < quantum)
            ejecucion = restante[idx];
        else
            ejecucion = quantum;

        agregar_tramo(res, procesos[idx], tiempo, tiempo + ejecucion);
        tiempo += ejecucion;
        restante[idx] -= ejecucion;

        // encolar procesos que llegaron mientras corria este turno
        encolar_llegadas_rr(procesos, n, encolado, &cola, tiempo);

        // si aun le queda rafaga vuelve al final de la cola
        if (restante[idx] > 0)
            cola_encolar(&cola, idx);
        else
            hechos++;
    }

    calcular_metricas(procesos, n, res);
}

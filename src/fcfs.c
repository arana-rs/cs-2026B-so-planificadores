#include "planificadores.h"
#include "reporte.h"

// ordena los procesos por tiempo de llegada usando burbuja (mantiene el orden si empatan)
void ordenar_por_llegada(Proceso lista[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (lista[j].llegada > lista[j + 1].llegada) {
                Proceso temp = lista[j];
                lista[j] = lista[j + 1];
                lista[j + 1] = temp;
            }
        }
    }
}

// ejecuta FCFS atendiendo cada proceso completo segun su orden de llegada
void planificar_fcfs(Proceso procesos[], int n, Resultado *res) {
    Proceso copia[MAX_PROCESOS];
    int tiempo = 0;

    iniciar_resultado(res, "FCFS");
    if (n <= 0)
        return;

    // copiamos el arreglo para no alterar el orden original
    for (int i = 0; i < n; i++)
        copia[i] = procesos[i];

    ordenar_por_llegada(copia, n);

    for (int i = 0; i < n; i++) {
        // si el proceso aun no llega, adelantamos el reloj
        if (tiempo < copia[i].llegada)
            tiempo = copia[i].llegada;

        agregar_tramo(res, copia[i], tiempo, tiempo + copia[i].rafaga);
        tiempo += copia[i].rafaga;
    }

    calcular_metricas(procesos, n, res);
}

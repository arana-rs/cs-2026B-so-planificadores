#include <stdio.h>
#include <sys/stat.h>

#include "extractor.h"
#include "planificadores.h"
#include "proceso.h"
#include "reporte.h"
#include "visualizador.h"

void mostrar_procesos(Proceso procesos[], int cantidad) {
    printf("\nProcesos extraidos: %d\n\n", cantidad);
    printf("%-8s %-20s %-5s %-10s %-6s %-6s %-6s %-6s\n",
           "PID", "NOMBRE", "EST", "CPU_TOT", "PRIO", "NICE", "LLEG", "RAF");
    printf("-------------------------------------------------------------------------\n");

    for (int i = 0; i < cantidad; i++) {
        printf("%-8d %-20s %-5c %-10lu %-6ld %-6ld %-6d %-6d\n",
               procesos[i].pid,
               procesos[i].nombre,
               procesos[i].estado,
               procesos[i].cpu_total,
               procesos[i].prioridad,
               procesos[i].nice,
               procesos[i].llegada,
               procesos[i].rafaga);
    }
}

int pedir_cantidad_procesos(void) {
    int n = 0;

    printf("\nCuantos procesos deseas extraer de /proc (1 - %d): ", MAX_PROCESOS);
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX_PROCESOS) {
        printf("Cantidad invalida. Usando 10 procesos.\n");
        n = 10;
    }

    return n;
}

int pedir_quantum(void) {
    int q = 0;

    printf("Ingresa el quantum para Round Robin: ");
    if (scanf("%d", &q) != 1 || q <= 0) {
        printf("Quantum invalido. Usando quantum = 3.\n");
        q = 3;
    }

    return q;
}

int cargar_y_guardar_procesos(Proceso procesos[]) {
    int n = pedir_cantidad_procesos();
    int cantidad = extraer_procesos(procesos, n);

    mostrar_procesos(procesos, cantidad);
    guardar_procesos_csv("salida/procesos.csv", procesos, cantidad);
    return cantidad;
}

void ejecutar_todos(Proceso procesos[], int cantidad) {
    Resultado resultados[4];
    int quantum = pedir_quantum();

    planificar_rr(procesos, cantidad, quantum, &resultados[0]);
    guardar_resultado_csv("salida/rr", &resultados[0]);

    planificar_fcfs(procesos, cantidad, &resultados[1]);
    guardar_resultado_csv("salida/fcfs", &resultados[1]);

    planificar_sjf(procesos, cantidad, &resultados[2]);
    guardar_resultado_csv("salida/sjf", &resultados[2]);

    planificar_cfs(procesos, cantidad, &resultados[3]);
    guardar_resultado_csv("salida/cfs", &resultados[3]);

    mostrar_tui_comparativa(resultados, 4);
}

void ejecutar_animado(Proceso procesos[], int cantidad) {
    Resultado res;
    int alg = 0;

    printf("Elige algoritmo para animar (1=RR, 2=FCFS, 3=SJF, 4=CFS): ");
    if (scanf("%d", &alg) != 1)
        return;

    if (alg == 1)
        planificar_rr(procesos, cantidad, pedir_quantum(), &res);
    else if (alg == 2)
        planificar_fcfs(procesos, cantidad, &res);
    else if (alg == 3)
        planificar_sjf(procesos, cantidad, &res);
    else if (alg == 4)
        planificar_cfs(procesos, cantidad, &res);
    else {
        printf("Algoritmo no valido.\n");
        return;
    }

    mostrar_gantt_animado(&res, 120);
}

int main(void) {
    Proceso procesos[MAX_PROCESOS];
    Resultado res;
    int cantidad;
    int opcion = -1;

    mkdir("salida", 0755);

    printf("=== Planificadores de CPU (Datos Reales /proc) ===\n");
    cantidad = cargar_y_guardar_procesos(procesos);
    if (cantidad <= 0) {
        printf("No se pudieron extraer procesos.\n");
        return 1;
    }

    while (opcion != 0) {
        printf("\n=== Menu ===\n");
        printf("1. Round Robin (RR)\n");
        printf("2. FCFS (First-Come, First-Served)\n");
        printf("3. SJF (Shortest-Job-First)\n");
        printf("4. CFS (Completely Fair Scheduler)\n");
        printf("5. Ejecutar los 4 y comparar (TUI)\n");
        printf("6. Simulacion animada paso a paso\n");
        printf("7. Volver a extraer procesos de /proc\n");
        printf("0. Salir\n");
        printf("Elige una opcion: ");

        if (scanf("%d", &opcion) != 1) {
            printf("Entrada invalida.\n");
            break;
        }

        if (opcion == 1) {
            int quantum = pedir_quantum();
            planificar_rr(procesos, cantidad, quantum, &res);
            mostrar_tui_visualizador(&res);
            guardar_resultado_csv("salida/rr", &res);
        } else if (opcion == 2) {
            planificar_fcfs(procesos, cantidad, &res);
            mostrar_tui_visualizador(&res);
            guardar_resultado_csv("salida/fcfs", &res);
        } else if (opcion == 3) {
            planificar_sjf(procesos, cantidad, &res);
            mostrar_tui_visualizador(&res);
            guardar_resultado_csv("salida/sjf", &res);
        } else if (opcion == 4) {
            planificar_cfs(procesos, cantidad, &res);
            mostrar_tui_visualizador(&res);
            guardar_resultado_csv("salida/cfs", &res);
        } else if (opcion == 5)
            ejecutar_todos(procesos, cantidad);
        else if (opcion == 6)
            ejecutar_animado(procesos, cantidad);
        else if (opcion == 7)
            cantidad = cargar_y_guardar_procesos(procesos);
        else if (opcion == 0)
            printf("Saliendo...\n");
        else
            printf("Opcion no valida.\n");
    }

    return 0;
}

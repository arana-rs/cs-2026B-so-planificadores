#include "planificadores.h"
#include "reporte.h"

// convierte el valor nice (-20..19) a un peso estilo Linux CFS (nice 0 = 1024)
double calcular_peso_nice(long nice) {
    double peso = 1024.0;

    // nice.clamp(-20, 19)
    if (nice < -20)
        nice = -20;
    if (nice > 19)
        nice = 19;

    for (long i = 0; i < nice; i++)
        peso = peso / 1.25;

    for (long i = 0; i > nice; i--)
        peso = peso * 1.25;

    return peso;
}

// busca el proceso listo con menor vruntime acumulado
int buscar_menor_vruntime(Proceso procesos[], int n, int restante[],
                          double vruntime[], int tiempo) {
    int mejor = -1;

    for (int i = 0; i < n; i++) {
        if (restante[i] <= 0)
            continue;

        if (procesos[i].llegada > tiempo)
            continue;

        if (mejor == -1 || vruntime[i] < vruntime[mejor])
            mejor = i;
    }

    return mejor;
}

// busca el menor tiempo de llegada pendiente por si la CPU queda libre
int siguiente_llegada_cfs(Proceso procesos[], int n, int restante[]) {
    int menor = -1;

    for (int i = 0; i < n; i++) {
        if (restante[i] <= 0)
            continue;

        if (menor == -1 || procesos[i].llegada < menor)
            menor = procesos[i].llegada;
    }

    return menor;
}

// ejecuta CFS atendiendo en cada tick al proceso con menor vruntime
void planificar_cfs(Proceso procesos[], int n, Resultado *res) {
    int restante[MAX_PROCESOS];
    double vruntime[MAX_PROCESOS];
    double peso[MAX_PROCESOS];
    int hechos = 0;
    int tiempo = 0;

    iniciar_resultado(res, "CFS");
    if (n <= 0)
        return;

    for (int i = 0; i < n; i++) {
        restante[i] = procesos[i].rafaga;
        vruntime[i] = 0.0;
        peso[i] = calcular_peso_nice(procesos[i].nice);
    }

    while (hechos < n) {
        int idx = buscar_menor_vruntime(procesos, n, restante, vruntime, tiempo);

        // si ningun proceso ha llegado todavia, adelantamos el reloj
        if (idx == -1) {
            tiempo = siguiente_llegada_cfs(procesos, n, restante);
            continue;
        }

        agregar_tramo(res, procesos[idx], tiempo, tiempo + 1);
        tiempo++;
        restante[idx]--;

        // los procesos con mayor peso (nice menor) aumentan su vruntime mas lento
        vruntime[idx] += 1024.0 / peso[idx];

        if (restante[idx] == 0)
            hechos++;
    }

    calcular_metricas(procesos, n, res);
}

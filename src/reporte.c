#include "reporte.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

void iniciar_resultado(Resultado *res, const char *algoritmo) {
    res->num_tramos = 0;
    res->num_procesos = 0;
    res->espera_promedio = 0.0;
    res->retorno_promedio = 0.0;
    res->respuesta_promedio = 0.0;
    snprintf(res->algoritmo, sizeof(res->algoritmo), "%s", algoritmo);
}

void agregar_tramo(Resultado *res, Proceso p, int inicio, int fin) {
    if (inicio >= fin)
        return;

    if (res->num_tramos > 0) {
        Tramo *ultimo = &res->tramos[res->num_tramos - 1];
        if (ultimo->pid == p.pid && ultimo->fin == inicio) {
            ultimo->fin = fin;
            return;
        }
    }

    if (res->num_tramos >= MAX_TRAMOS)
        return;

    Tramo *t = &res->tramos[res->num_tramos];
    t->pid = p.pid;
    snprintf(t->nombre, sizeof(t->nombre), "%s", p.nombre);
    t->inicio = inicio;
    t->fin = fin;
    res->num_tramos++;
}

MetricaProceso calcular_metrica_proceso(Proceso p, Tramo tramos[], int num_tramos) {
    MetricaProceso m;
    int j;
    bool encontro = false;

    m.pid = p.pid;
    snprintf(m.nombre, sizeof(m.nombre), "%s", p.nombre);
    m.llegada = p.llegada;
    m.rafaga = p.rafaga;
    m.inicio = 0;
    m.fin = 0;

    for (j = 0; j < num_tramos; j++) {
        if (tramos[j].pid != p.pid)
            continue;

        if (!encontro) {
            m.inicio = tramos[j].inicio;
            encontro = true;
        }
        m.fin = tramos[j].fin;
    }

    m.retorno = m.fin - m.llegada;
    m.espera = m.retorno - m.rafaga;
    m.respuesta = m.inicio - m.llegada;
    return m;
}

void calcular_metricas(Proceso procesos[], int n, Resultado *res) {
    int i;
    double suma_espera = 0.0;
    double suma_retorno = 0.0;
    double suma_respuesta = 0.0;

    res->num_procesos = n;
    if (n <= 0)
        return;

    for (i = 0; i < n; i++) {
        MetricaProceso m = calcular_metrica_proceso(procesos[i], res->tramos, res->num_tramos);
        res->metricas[i] = m;
        suma_espera += m.espera;
        suma_retorno += m.retorno;
        suma_respuesta += m.respuesta;
    }

    res->espera_promedio = suma_espera / n;
    res->retorno_promedio = suma_retorno / n;
    res->respuesta_promedio = suma_respuesta / n;
}

void mostrar_gantt(Resultado *res) {
    int i;

    printf("\n--- Diagrama de Gantt (%s) ---\n", res->algoritmo);
    for (i = 0; i < res->num_tramos; i++) {
        Tramo t = res->tramos[i];
        printf("[%d..%d] PID %d (%s)\n", t.inicio, t.fin, t.pid, t.nombre);
    }
}

void mostrar_tabla_metricas(Resultado *res) {
    int i;

    printf("\n--- Metricas por Proceso (%s) ---\n", res->algoritmo);
    printf("%-8s %-20s %-6s %-6s %-6s %-6s %-7s %-7s %-7s\n",
           "PID", "NOMBRE", "LLEG", "RAF", "INI", "FIN", "RET", "ESP", "RESP");
    printf("-----------------------------------------------------------------------------\n");

    for (i = 0; i < res->num_procesos; i++) {
        MetricaProceso m = res->metricas[i];
        printf("%-8d %-20s %-6d %-6d %-6d %-6d %-7d %-7d %-7d\n",
               m.pid, m.nombre, m.llegada, m.rafaga,
               m.inicio, m.fin, m.retorno, m.espera, m.respuesta);
    }

    printf("\nTiempo de espera promedio   : %.2f\n", res->espera_promedio);
    printf("Tiempo de retorno promedio  : %.2f\n", res->retorno_promedio);
    printf("Tiempo de respuesta promedio: %.2f\n", res->respuesta_promedio);
}

void mostrar_resultado(Resultado *res) {
    mostrar_gantt(res);
    mostrar_tabla_metricas(res);
}

void guardar_procesos_csv(const char *ruta, Proceso procesos[], int n) {
    FILE *archivo;
    int i;

    archivo = fopen(ruta, "w");
    if (archivo == NULL) {
        perror("No se pudo guardar procesos CSV");
        return;
    }

    fprintf(archivo, "pid,nombre,estado,cpu_total,start_time,prioridad,nice,llegada,rafaga\n");
    for (i = 0; i < n; i++) {
        Proceso p = procesos[i];
        fprintf(archivo, "%d,%s,%c,%lu,%llu,%ld,%ld,%d,%d\n",
                p.pid, p.nombre, p.estado, p.cpu_total, p.start_time,
                p.prioridad, p.nice, p.llegada, p.rafaga);
    }

    fclose(archivo);
}

void guardar_tramos_csv(const char *prefijo, Resultado *res) {
    char ruta[512];
    FILE *archivo;
    int i;

    snprintf(ruta, sizeof(ruta), "%s_tramos.csv", prefijo);
    archivo = fopen(ruta, "w");
    if (archivo == NULL) {
        perror("No se pudo guardar tramos CSV");
        return;
    }

    fprintf(archivo, "pid,nombre,inicio,fin\n");
    for (i = 0; i < res->num_tramos; i++) {
        Tramo t = res->tramos[i];
        fprintf(archivo, "%d,%s,%d,%d\n", t.pid, t.nombre, t.inicio, t.fin);
    }

    fclose(archivo);
}

void guardar_metricas_csv(const char *prefijo, Resultado *res) {
    char ruta[512];
    FILE *archivo;
    int i;

    snprintf(ruta, sizeof(ruta), "%s_metricas.csv", prefijo);
    archivo = fopen(ruta, "w");
    if (archivo == NULL) {
        perror("No se pudo guardar metricas CSV");
        return;
    }

    fprintf(archivo, "pid,nombre,llegada,rafaga,inicio,fin,retorno,espera,respuesta\n");
    for (i = 0; i < res->num_procesos; i++) {
        MetricaProceso m = res->metricas[i];
        fprintf(archivo, "%d,%s,%d,%d,%d,%d,%d,%d,%d\n",
                m.pid, m.nombre, m.llegada, m.rafaga,
                m.inicio, m.fin, m.retorno, m.espera, m.respuesta);
    }

    fclose(archivo);
}

void guardar_resumen_csv(const char *prefijo, Resultado *res) {
    char ruta[512];
    FILE *archivo;

    snprintf(ruta, sizeof(ruta), "%s_resumen.csv", prefijo);
    archivo = fopen(ruta, "w");
    if (archivo == NULL) {
        perror("No se pudo guardar resumen CSV");
        return;
    }

    fprintf(archivo, "algoritmo,num_procesos,espera_promedio,retorno_promedio,respuesta_promedio\n");
    fprintf(archivo, "%s,%d,%.2f,%.2f,%.2f\n",
            res->algoritmo, res->num_procesos,
            res->espera_promedio, res->retorno_promedio, res->respuesta_promedio);

    fclose(archivo);
}

void guardar_resultado_csv(const char *prefijo, Resultado *res) {
    guardar_tramos_csv(prefijo, res);
    guardar_metricas_csv(prefijo, res);
    guardar_resumen_csv(prefijo, res);
}

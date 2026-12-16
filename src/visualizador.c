#include "visualizador.h"
#include "reporte.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#define MAX_ANCHO_FILA 78
#define MAX_COLS_MAPA 42
#define MAX_LINEAS_TUI 1024
#define MAX_LARGO_LINEA 256

const char *COLORES_FONDO[8] = {
    "\033[44;97m", "\033[42;30m", "\033[43;30m", "\033[45;97m",
    "\033[46;30m", "\033[41;97m", "\033[104;30m", "\033[102;30m"
};
const char *COLORES_TEXTO[8] = {
    "\033[94m", "\033[92m", "\033[93m", "\033[95m",
    "\033[96m", "\033[91m", "\033[34m", "\033[32m"
};
const char *ANSI_RESET = "\033[0m";
const char *ANSI_BOLD  = "\033[1m";
const char *ANSI_DIM   = "\033[2m";

int color_de_pid(Resultado *res, int pid) {
    for (int i = 0; i < res->num_procesos; i++)
        if (res->metricas[i].pid == pid) return i % 8;
    return 0;
}

void repetir(char c, int n) {
    for (int i = 0; i < n; i++) putchar(c);
}

int ancho_tramo(Tramo t) {
    char etq[32];
    int len = snprintf(etq, sizeof(etq), "P%d", t.pid);
    int w = (t.fin - t.inicio) * 2;
    if (w > 16) w = 16;
    return w < len + 2 ? len + 2 : w;
}

void calcular_stats_cpu(Resultado *res, int *total_out, int *cpu_out, int *cambios_out) {
    int total = 0, cpu = 0, cambios = 0, t_act = 0, ult_pid = -1;
    for (int i = 0; i < res->num_tramos; i++) {
        Tramo t = res->tramos[i];
        if (t.fin <= t.inicio) continue;
        if (ult_pid != -1 && (t.pid != ult_pid || t.inicio > t_act)) cambios++;
        cpu += t.fin - t.inicio;
        if (t.fin > t_act) t_act = t.fin;
        if (t.fin > total) total = t.fin;
        ult_pid = t.pid;
    }
    *total_out = total;
    *cpu_out = cpu;
    *cambios_out = cambios;
}

void mostrar_gantt_visual(Resultado *res) {
    printf("\n%s+----------------------------------------------------------------------------+\n", ANSI_BOLD);
    printf("|  DIAGRAMA DE GANTT - %-54s|\n", res->algoritmo);
    printf("+----------------------------------------------------------------------------+%s\n", ANSI_RESET);
    if (res->num_tramos <= 0) {
        printf("No hay tramos para visualizar.\n");
        return;
    }

    printf("\n");
    for (int idx = 0; idx < res->num_tramos;) {
        int desde = idx, ancho_fila = 1, anchos[MAX_TRAMOS];
        while (idx < res->num_tramos) {
            int w = ancho_tramo(res->tramos[idx]);
            if (idx > desde && ancho_fila + w + 1 > MAX_ANCHO_FILA) break;
            anchos[idx++] = w;
            ancho_fila += w + 1;
        }
        for (int i = desde; i < idx; i++) { putchar('+'); repetir('-', anchos[i]); }
        printf("+\n");
        for (int i = desde; i < idx; i++) {
            char etq[32];
            int len = snprintf(etq, sizeof(etq), "P%d", res->tramos[i].pid);
            int izq = (anchos[i] - len) / 2, der = anchos[i] - len - izq;
            printf("|%s", COLORES_FONDO[color_de_pid(res, res->tramos[i].pid)]);
            repetir(' ', izq); printf("%s", etq); repetir(' ', der);
            printf("%s", ANSI_RESET);
        }
        printf("|\n");
        for (int i = desde; i < idx; i++) { putchar('+'); repetir('-', anchos[i]); }
        printf("+\n");

        char num[32];
        int borde_col = 0, col_actual = snprintf(num, sizeof(num), "%d", res->tramos[desde].inicio);
        printf("%s%s", ANSI_DIM, num);
        for (int i = desde; i < idx; i++) {
            borde_col += 1 + anchos[i];
            int esp = borde_col - col_actual;
            if (esp < 1) esp = 1;
            repetir(' ', esp);
            col_actual += esp + snprintf(num, sizeof(num), "%d", res->tramos[i].fin);
            printf("%s", num);
        }
        printf("%s\n", ANSI_RESET);
    }

    printf("\nLeyenda de procesos:\n");
    for (int i = 0; i < res->num_procesos; i++) {
        char etq[32];
        snprintf(etq, sizeof(etq), "P%d (%.12s)", res->metricas[i].pid, res->metricas[i].nombre);
        printf("  %s  %s %-22s", COLORES_FONDO[i % 8], ANSI_RESET, etq);
        if ((i + 1) % 3 == 0 && i + 1 < res->num_procesos) printf("\n");
    }

    printf("\n\nOrden de atencion:\n  ");
    for (int i = 0, col = 2; i < res->num_tramos; i++) {
        char item[64];
        int len = snprintf(item, sizeof(item), i + 1 < res->num_tramos ? "P%d[%d-%d] -> " : "P%d[%d-%d]",
                           res->tramos[i].pid, res->tramos[i].inicio, res->tramos[i].fin);
        if (col + len > MAX_ANCHO_FILA && col > 2) { printf("\n  "); col = 2; }
        printf("%s", item);
        col += len;
    }
    printf("\n");
}

void mostrar_mapa_procesos(Resultado *res) {
    int total = 0;
    for (int i = 0; i < res->num_tramos; i++)
        if (res->tramos[i].fin > total) total = res->tramos[i].fin;

    printf("\n%s+----------------------------------------------------------------------------+\n", ANSI_BOLD);
    printf("|  ACTIVIDAD POR PROCESO EN EL TIEMPO - %-37s|\n", res->algoritmo);
    printf("+----------------------------------------------------------------------------+%s\n", ANSI_RESET);
    if (res->num_procesos <= 0 || total <= 0) {
        printf("No hay datos suficientes para el mapa.\n");
        return;
    }

    int escala = (total + MAX_COLS_MAPA - 1) / MAX_COLS_MAPA;
    if (escala < 1) escala = 1;
    int cols = (total + escala - 1) / escala;
    if (escala > 1)
        printf("%s(Escala: 1 columna = %d ticks, total = %d ticks)%s\n", ANSI_DIM, escala, total, ANSI_RESET);

    char regla[MAX_COLS_MAPA + 1];
    memset(regla, ' ', cols);
    regla[cols] = '\0';
    for (int c = 0, paso = cols <= 25 ? 5 : 10; c < cols; c += paso) {
        char num[16];
        int len = snprintf(num, sizeof(num), "%d", c * escala);
        if (c + len <= cols) memcpy(regla + c, num, len);
    }
    char fin_txt[16];
    int lfin = snprintf(fin_txt, sizeof(fin_txt), "%d", total);
    if (cols >= lfin) {
        bool choca = false;
        for (int k = cols - lfin; k < cols; k++)
            if (regla[k] != ' ') choca = true;
        if (!choca) memcpy(regla + cols - lfin, fin_txt, lfin);
    }

    printf("%-19s|%s%s%s|\n", "Proceso", ANSI_DIM, regla, ANSI_RESET);
    repetir('-', 19); putchar('+'); repetir('-', cols); printf("+\n");

    for (int i = 0; i < res->num_procesos; i++) {
        MetricaProceso m = res->metricas[i];
        char etq[32];
        snprintf(etq, sizeof(etq), "P%d %.11s", m.pid, m.nombre);
        printf("%-19s|", etq);
        for (int c = 0; c < cols; c++) {
            int t0 = c * escala, t1 = (c + 1) * escala;
            if (t1 > total) t1 = total;
            bool run = false;
            for (int k = 0; k < res->num_tramos && !run; k++)
                run = res->tramos[k].pid == m.pid && res->tramos[k].inicio < t1 && res->tramos[k].fin > t0;
            if (run) printf("%s%s#%s", COLORES_TEXTO[i % 8], ANSI_BOLD, ANSI_RESET);
            else if (m.llegada < t1 && m.fin > t0) printf("%s.%s", ANSI_DIM, ANSI_RESET);
            else putchar(' ');
        }
        printf("| Esp:%3d Fin:%3d\n", m.espera, m.fin);
    }

    repetir('-', 19); putchar('+'); repetir('-', cols); printf("+\n");
    printf("Referencia: %s#%s Ejecutando   %s.%s Esperando   (espacio) Fuera\n",
           ANSI_BOLD, ANSI_RESET, ANSI_DIM, ANSI_RESET);
}

void mostrar_resumen_cpu(Resultado *res) {
    if (res->num_tramos <= 0 || res->num_procesos <= 0) return;

    int total, cpu, cambios;
    calcular_stats_cpu(res, &total, &cpu, &cambios);

    int emin = res->metricas[0].espera, emax = res->metricas[0].espera;
    for (int i = 1; i < res->num_procesos; i++) {
        if (res->metricas[i].espera < emin) emin = res->metricas[i].espera;
        if (res->metricas[i].espera > emax) emax = res->metricas[i].espera;
    }

    printf("\nResumen CPU (%s):\n", res->algoritmo);
    printf("  Espera prom: %.2f | Retorno prom: %.2f | Respuesta prom: %.2f\n",
           res->espera_promedio, res->retorno_promedio, res->respuesta_promedio);
    printf("  Tiempo total: %d ticks | Activa: %d | IDLE: %d | Uso CPU: %.2f%%\n",
           total, cpu, total - cpu, total > 0 ? cpu * 100.0 / total : 0.0);
    printf("  Cambios de contexto: %d | Throughput: %.2f proc/tick | Espera min/max: %d / %d\n",
           cambios, total > 0 ? (double)res->num_procesos / total : 0.0, emin, emax);
}

void mostrar_comparativa_visual(Resultado resultados[], int n) {
    if (n <= 0) return;

    int mejor = 0;
    double max_esp = 0.0;
    for (int i = 0; i < n; i++) {
        if (resultados[i].espera_promedio < resultados[mejor].espera_promedio) mejor = i;
        if (resultados[i].espera_promedio > max_esp) max_esp = resultados[i].espera_promedio;
    }

    printf("\n%s+----------------------------------------------------------------------------+\n", ANSI_BOLD);
    printf("|                       COMPARATIVA DE PLANIFICADORES                        |\n");
    printf("+----------------------------------------------------------------------------+%s\n", ANSI_RESET);
    printf("%-16s %-6s %-9s %-9s %-9s %-10s %-7s\n",
           "Planificador", "Proc", "Espera", "Retorno", "Resp.", "Uso CPU", "Camb.");
    repetir('-', 78); putchar('\n');

    for (int i = 0; i < n; i++) {
        int total, cpu, cambios;
        calcular_stats_cpu(&resultados[i], &total, &cpu, &cambios);
        double uso = total > 0 ? cpu * 100.0 / total : 0.0;
        if (i == mejor) printf("%s", ANSI_BOLD);
        printf("%-16s %-6d %-9.2f %-9.2f %-9.2f %6.2f%%    %-7d\n",
               resultados[i].algoritmo, resultados[i].num_procesos,
               resultados[i].espera_promedio, resultados[i].retorno_promedio,
               resultados[i].respuesta_promedio, uso, cambios);
        if (i == mejor) printf("%s", ANSI_RESET);
    }

    printf("\nTiempo de Espera Promedio (menor es mejor):\n");
    for (int i = 0; i < n; i++) {
        int largo = max_esp > 0.0 ? (int)(resultados[i].espera_promedio * 30.0 / max_esp + 0.5) : 1;
        if (largo < 1) largo = 1;
        const char *col = i == mejor ? "\033[42;30m" : "\033[44;97m";
        printf("  %-14s %s", resultados[i].algoritmo, col);
        repetir(' ', largo);
        printf("%s %.2f ticks%s\n", ANSI_RESET, resultados[i].espera_promedio,
               i == mejor ? "  <<< MEJOR" : "");
    }

    int mejor_resp = 0;
    double max_resp = 0.0;
    for (int i = 0; i < n; i++) {
        if (resultados[i].respuesta_promedio < resultados[mejor_resp].respuesta_promedio) mejor_resp = i;
        if (resultados[i].respuesta_promedio > max_resp) max_resp = resultados[i].respuesta_promedio;
    }

    printf("\nTiempo de Respuesta Promedio (menor es mejor):\n");
    for (int i = 0; i < n; i++) {
        int largo = max_resp > 0.0 ? (int)(resultados[i].respuesta_promedio * 30.0 / max_resp + 0.5) : 1;
        if (largo < 1) largo = 1;
        const char *col = i == mejor_resp ? "\033[42;30m" : "\033[46;30m";
        printf("  %-14s %s", resultados[i].algoritmo, col);
        repetir(' ', largo);
        printf("%s %.2f ticks%s\n", ANSI_RESET, resultados[i].respuesta_promedio,
               i == mejor_resp ? "  <<< MEJOR" : "");
    }

    printf("\nEspera por Proceso (ticks):\n");
    printf("%-8s %-15s %-4s", "PID", "Nombre", "Raf");
    for (int j = 0; j < n; j++) printf(" %-10s", resultados[j].algoritmo);
    putchar('\n');
    repetir('-', 78); putchar('\n');

    for (int i = 0; i < resultados[0].num_procesos; i++) {
        MetricaProceso m = resultados[0].metricas[i];
        printf("%-8d %-15.15s %-4d", m.pid, m.nombre, m.rafaga);
        for (int j = 0; j < n; j++) printf(" %-10d", resultados[j].metricas[i].espera);
        putchar('\n');
    }
}

void mostrar_visualizacion(Resultado *res) {
    mostrar_gantt_visual(res);
    mostrar_mapa_procesos(res);
    mostrar_tabla_metricas(res);
    mostrar_resumen_cpu(res);
}

int leer_tecla_tui(void) {
    struct termios orig, raw;
    char c = 0;
    tcgetattr(STDIN_FILENO, &orig);
    raw = orig;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);

    if (read(STDIN_FILENO, &c, 1) <= 0) c = 'q';
    if (c == '\033') {
        char seq[3] = {0};
        raw.c_cc[VMIN] = 0; raw.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && seq[0] == '[' && read(STDIN_FILENO, &seq[1], 1) == 1) {
            if (seq[1] == 'A') c = 'k';
            else if (seq[1] == 'B') c = 'j';
            else if ((seq[1] == '5' || seq[1] == '6') && read(STDIN_FILENO, &seq[2], 1) == 1 && seq[2] == '~')
                c = seq[1] == '5' ? 'b' : ' ';
            else c = 0;
        } else c = 0;
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &orig);
    return c;
}

void paginar_tui(FILE *tmp) {
    char lineas[MAX_LINEAS_TUI][MAX_LARGO_LINEA];
    int total = 0;
    rewind(tmp);
    while (total < MAX_LINEAS_TUI && fgets(lineas[total], MAX_LARGO_LINEA, tmp)) {
        lineas[total][strcspn(lineas[total], "\n")] = '\0';
        total++;
    }
    fclose(tmp);
    if (total <= 0) return;

    printf("\033[?1049h\033[?25l");
    for (int offset = 0;;) {
        struct winsize ws;
        int alto = (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) != -1 && ws.ws_row >= 5) ? ws.ws_row : 24;
        int pag = alto - 1;
        int max_off = total > pag ? total - pag : 0;
        if (offset < 0) offset = 0;
        if (offset > max_off) offset = max_off;

        int fin = offset + pag > total ? total : offset + pag;
        printf("\033[2J\033[H");
        for (int i = offset; i < fin; i++) printf("%s\n", lineas[i]);
        printf("\033[%d;1H\033[7m [j/k Flechas] Mover  [Esp/b] Pag  [g/G] Top/Fin  [q] Menu (%d-%d/%d) \033[0m",
               alto, offset + 1, fin, total);
        fflush(stdout);

        int c = leer_tecla_tui();
        if (c == 'q' || c == 'Q') break;
        else if (c == 'k' || c == 'K') offset--;
        else if (c == 'j' || c == 'J' || c == '\n' || c == '\r') offset++;
        else if (c == 'b' || c == 'B' || c == 'u' || c == 'U') offset -= pag;
        else if (c == ' ' || c == 'd' || c == 'D') offset += pag;
        else if (c == 'g') offset = 0;
        else if (c == 'G') offset = max_off;
    }
    printf("\033[?25h\033[?1049l");
    fflush(stdout);
}

void mostrar_tui_visualizador(Resultado *res) {
    if (!isatty(STDIN_FILENO)) {
        mostrar_gantt_visual(res);
        mostrar_mapa_procesos(res);
        mostrar_resumen_cpu(res);
        return;
    }
    FILE *tmp = tmpfile();
    if (!tmp) return;
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    dup2(fileno(tmp), STDOUT_FILENO);
    mostrar_gantt_visual(res);
    mostrar_mapa_procesos(res);
    mostrar_resumen_cpu(res);
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    paginar_tui(tmp);
}

void mostrar_tui_comparativa(Resultado resultados[], int cantidad) {
    if (!isatty(STDIN_FILENO)) {
        mostrar_comparativa_visual(resultados, cantidad);
        return;
    }
    FILE *tmp = tmpfile();
    if (!tmp) return;
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    dup2(fileno(tmp), STDOUT_FILENO);
    mostrar_comparativa_visual(resultados, cantidad);
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    paginar_tui(tmp);
}

void mostrar_gantt_animado(Resultado *res, int delay_ms) {
    int total = 0, cpu = 0, cambios = 0;
    calcular_stats_cpu(res, &total, &cpu, &cambios);
    if (res->num_tramos <= 0 || total <= 0) {
        printf("No hay tramos para animar.\n");
        return;
    }
    if (!isatty(STDIN_FILENO)) delay_ms = 0;

    printf("\n%s[Simulacion paso a paso - %s]%s\n", ANSI_BOLD, res->algoritmo, ANSI_RESET);
    for (int i = 0; i < res->num_tramos; i++) {
        Tramo tr = res->tramos[i];
        const char *col = COLORES_FONDO[color_de_pid(res, tr.pid)];
        for (int t = tr.inicio; t < tr.fin; t++) {
            int prog = (t + 1) * 20 / total;
            printf("t=%3d [", t);
            repetir('#', prog);
            repetir('.', 20 - prog);
            printf("] %s P%-4d %s %.18s\n", col, tr.pid, ANSI_RESET, tr.nombre);
            fflush(stdout);
            if (delay_ms > 0) usleep(delay_ms * 1000);
        }
    }
}

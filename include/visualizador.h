#ifndef VISUALIZADOR_H
#define VISUALIZADOR_H

#include "planificadores.h"

// muestra el diagrama de Gantt en bloques con color, leyenda y orden de atencion
void mostrar_gantt_visual(Resultado *res);

// muestra el mapa de actividad por proceso (# ejecutando, . esperando)
void mostrar_mapa_procesos(Resultado *res);

// muestra estadisticas de CPU (uso, cambios de contexto, throughput y min/max)
void mostrar_resumen_cpu(Resultado *res);

// muestra el reporte visual completo del planificador
void mostrar_visualizacion(Resultado *res);

// abre una mini TUI tipo less con el Gantt y el mapa + resumen, sale con 'q'
void mostrar_tui_visualizador(Resultado *res);

// abre la mini TUI comparativa con tabla, barras de espera y detalle de los N planificadores
void mostrar_tui_comparativa(Resultado resultados[], int cantidad);

// imprime la ejecucion tick a tick con una pausa en milisegundos
void mostrar_gantt_animado(Resultado *res, int delay_ms);

#endif

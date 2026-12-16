#ifndef EXTRACTOR_H
#define EXTRACTOR_H

#include "proceso.h"

/*
 * Lee hasta max_procesos desde /proc/[pid]/stat y los guarda en lista.
 * Devuelve la cantidad de procesos leidos.
 */
int extraer_procesos(Proceso lista[], int max_procesos);

#endif

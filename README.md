# Planificadores de CPU (Linux `/proc` en C)

Proyecto del curso de Sistemas Operativos. Lee procesos reales del sistema operativo desde `/proc/<pid>/stat`, convierte su uso de CPU (`utime + stime`) a ráfagas manejables y simula 4 planificadores de CPU:

1. **Round Robin (RR)**: obligatorio, por turnos con `quantum` configurable (`src/rr.c`)
2. **FCFS**: primero en llegar, primero en ser atendido (`src/fcfs.c`)
3. **SJF**: ráfaga más corta primero (`src/sjf.c`)
4. **CFS**: planificador investigado, usa `nice` y `vruntime` (`src/cfs.c`)

## Requisitos

- Linux (usa `/proc`)
- `gcc` y `make`

## Compilar y ejecutar

```bash
make
./planificador
```

Para limpiar archivos compilados:

```bash
make clean
```

## Uso básico

1. Al iniciar, ingresa cuántos procesos quieres extraer de `/proc` (1 a 100).
2. En el menú elige un planificador (`1..4`), la comparativa de los 4 (`5`), la simulación animada (`6`) o volver a extraer procesos (`7`).
3. En la vista TUI (`1..5`) puedes moverte como en `less`:
   - `j` / `k` o flechas `↓` / `↑`: bajar o subir línea por línea
   - `Espacio` / `b`: bajar o subir una página
   - `g` / `G`: ir al inicio o al final
   - `q`: volver al menú

## Archivos generados

Cada ejecución guarda automáticamente los datos procesados en `salida/`:

- `salida/procesos.csv`: procesos extraídos de `/proc`
- `salida/<alg>_tramos.csv`: ejecución en el tiempo (`inicio..fin`)
- `salida/<alg>_metricas.csv`: métricas por proceso
- `salida/<alg>_resumen.csv`: promedios de espera, retorno y respuesta

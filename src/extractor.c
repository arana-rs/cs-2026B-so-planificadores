#include "extractor.h"

// std::fs en mi rust deidad
#include <dirent.h> 
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// retorno false si la cadena no es un numero
// retorno true en caso contrario
bool es_numero(const char *texto) {
    if (texto == NULL || texto[0] == '\0')
        return false;
    
    int i = 0;
    while (texto[i] != '\0') {
        if (texto[i] < '0' || texto[i] > '9')
            return false;
        i++;
    }

    return true;
}

// se valida el contenido de /proc/<N>/stat y se lee en `linea`
bool leer_linea_stat(const char *pid_texto, char *linea, int tam_linea) {
    char ruta[512];
    FILE *archivo;

    snprintf(ruta, sizeof(ruta), "/proc/%s/stat", pid_texto);
    archivo = fopen(ruta, "r");
    // si el proceso termino antes de ejecutar esta funcion se puede dar el caso de un archivo no existente
    if (archivo == NULL)
        return false;
    

    // caso donde se lee y el archivo esta vacio
    if (fgets(linea, tam_linea, archivo) == NULL) {
        fclose(archivo);
        return false;
    }

    fclose(archivo);
    return true;
}

// se extrae el nombre del proceso y se copia a nombre
// se devuelve el indice a lo que queda de la string
int extraer_nombre(const char *linea, char *nombre, int tam_nombre) {
    const char *inicio;
    const char *fin;
    int largo;

    inicio = strchr(linea, '(');
    fin = strrchr(linea, ')');
    if (inicio == NULL || fin == NULL || fin <= inicio)
        return -1;

    largo = (int)(fin - inicio - 1);
    if (largo >= tam_nombre)
        largo = tam_nombre - 1;

    strncpy(nombre, inicio + 1, largo);
    nombre[largo] = '\0';

    return (int)(fin - linea) + 1;
}

// se consegue los valores necesarios para nuestro struct `Proceso *p` six
bool leer_datos_stat(const char *resto, Proceso *p) {
    char estado;
    unsigned long utime, stime;
    long prioridad, nice;
    unsigned long long start_time;
    int leidos;

    // ignormos campos no usados
    leidos = sscanf(
        resto,
        " %c %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %lu %lu %*s %*s %ld %ld %*s %*s %llu",
        &estado,
        &utime, &stime,
        &prioridad, &nice,
        &start_time
    );

    if (leidos != 6)
        return false;

    // tiempo total de CPU acumulado tiene que ser mayor a 0, por proposito de pseudo-calcular rafagas y esa wea
    if (utime + stime == 0)
        return false;

    p->estado = estado;
    p->cpu_total = utime + stime;
    p->start_time = start_time;
    p->prioridad = prioridad;
    p->nice = nice;

    return true;
}

// convierte cpu_total (que puede ser muy grande) a una rafaga manejable
// contando cuantas veces se puede dividir entre 2
int calcular_rafaga(unsigned long cpu_total) {
    int rafaga = 1;

    while (cpu_total > 1) {
        cpu_total = cpu_total / 2;
        rafaga++;
    }

    return rafaga;
}

// leemos, validamos y parseamos el pid recivido a un struct Proceso
bool leer_proceso(const char *pid_texto, Proceso *p) {
    char linea[1024];
    int indice;

    if (!leer_linea_stat(pid_texto, linea, sizeof(linea)))
        return false;

    indice = extraer_nombre(linea, p->nombre, sizeof(p->nombre));
    if (indice < 0)
        return false;

    if (!leer_datos_stat(&linea[indice], p))
        return false;

    p->pid = atoi(pid_texto);
    p->llegada = 0;
    p->rafaga = calcular_rafaga(p->cpu_total);
    return true;
}

// extraemos una cantidad de max_procesos y los metemos a `lista[]`
int extraer_procesos(Proceso lista[], int max_procesos) {
    DIR *dir;
    struct dirent *entrada;
    int cantidad = 0;

    if (lista == NULL || max_procesos <= 0)
        return 0;

    dir = opendir("/proc");
    if (dir == NULL) {
        perror("/proc no se pudo abrir");
        return 0;
    }

    // recorremos todos los archivos de la carpeta hasta que tengamos la cantidad de max_procesos en `lista[]`
    while ((entrada = readdir(dir)) != NULL && cantidad < max_procesos) {
        Proceso p;

        if (!es_numero(entrada->d_name))
            continue;

        if (leer_proceso(entrada->d_name, &p)) {
            lista[cantidad] = p;
            cantidad++;
        }
    }

    closedir(dir);
    return cantidad;
}

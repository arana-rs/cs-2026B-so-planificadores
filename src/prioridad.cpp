#include "planificadores.h"

#include <algorithm>
#include <vector>

using namespace std;

static bool compararLlegada(Proceso a, Proceso b) {
    if (a.llegada != b.llegada)
        return a.llegada < b.llegada;
    return a.pid < b.pid;
}

vector<Tramo> porPrioridad(const vector<Proceso>& procesos) {
    vector<Proceso> lista = procesos;
    sort(lista.begin(), lista.end(), compararLlegada);

    int n = lista.size();
    vector<int> restante(n);
    vector<int> prioridadActual(n);
    vector<int> esperaActual(n, 0);

    for (int i = 0; i < n; i++) {
        restante[i] = lista[i].rafaga;
        prioridadActual[i] = lista[i].prioridad;
    }

    int intervaloEnvejecimiento = 5;
    int tiempo = 0, completados = 0;
    vector<Tramo> linea;

    while (completados < n) {
        int elegido = -1;

        for (int i = 0; i < n; i++) {
            if (lista[i].llegada <= tiempo && restante[i] > 0) {
                if (elegido == -1) {
                    elegido = i;
                } else if (prioridadActual[i] < prioridadActual[elegido]) {
                    elegido = i;
                } else if (prioridadActual[i] == prioridadActual[elegido]) {
                    if (lista[i].llegada < lista[elegido].llegada) {
                        elegido = i;
                    } else if (lista[i].llegada == lista[elegido].llegada && lista[i].pid < lista[elegido].pid) {
                        elegido = i;
                    }
                }
            }
        }

        if (elegido == -1) {
            tiempo++;
            continue;
        }

        if (!linea.empty() && linea.back().pid == lista[elegido].pid && linea.back().fin == tiempo) {
            linea.back().fin = tiempo + 1;
        } else {
            Tramo t = {lista[elegido].pid, tiempo, tiempo + 1};
            linea.push_back(t);
        }

        restante[elegido]--;
        esperaActual[elegido] = 0;

        if (restante[elegido] == 0) {
            completados++;
        }

        for (int j = 0; j < n; j++) {
            if (j != elegido && lista[j].llegada <= tiempo && restante[j] > 0) {
                esperaActual[j]++;
                if (esperaActual[j] >= intervaloEnvejecimiento) {
                    if (prioridadActual[j] > -20) {
                        prioridadActual[j]--;
                    }
                    esperaActual[j] = 0;
                }
            }
        }

        tiempo++;
    }

    return linea;
}

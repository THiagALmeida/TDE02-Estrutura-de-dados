#include <stdlib.h>

#include "grafo.h"

/* Lista de adjacência */
typedef struct Aresta {
    int destino;
    struct Aresta *proxima;
} Aresta;

struct Grafo {
    int vertices;
    Aresta **adjacencia;
};

Grafo *grafo_criar(int vertices)
{
    if (vertices <= 0)
        return NULL;
    Grafo *g = malloc(sizeof *g);
    if (!g)
        return NULL;
    g->adjacencia = calloc((size_t)vertices, sizeof *g->adjacencia);
    if (!g->adjacencia) {
        free(g);
        return NULL;
    }
    g->vertices = vertices;
    return g;
}

void grafo_destruir(Grafo *g)
{
    if (!g)
        return;
    for (int v = 0; v < g->vertices; v++) {
        Aresta *a = g->adjacencia[v];
        while (a) {
            Aresta *proxima = a->proxima;
            free(a);
            a = proxima;
        }
    }
    free(g->adjacencia);
    free(g);
}

static int ligados(const Grafo *g, int a, int b)
{
    for (const Aresta *x = g->adjacencia[a]; x; x = x->proxima)
        if (x->destino == b)
            return 1;
    return 0;
}

/* Aresta não direcionada (ida e volta) */
int grafo_ligar(Grafo *g, int a, int b)
{
    if (a < 0 || b < 0 || a >= g->vertices || b >= g->vertices || a == b)
        return -1;
    if (ligados(g, a, b))
        return 1;
    Aresta *ida = malloc(sizeof *ida);
    Aresta *volta = malloc(sizeof *volta);
    if (!ida || !volta) {
        free(ida);
        free(volta);
        return -1;
    }
    ida->destino = b;
    ida->proxima = g->adjacencia[a];
    g->adjacencia[a] = ida;
    volta->destino = a;
    volta->proxima = g->adjacencia[b];
    g->adjacencia[b] = volta;
    return 0;
}

int grafo_vertices(const Grafo *g)
{
    return g->vertices;
}

/* BFS: menor número de arestas e vetor pai */
int grafo_bfs(const Grafo *g, int origem, int *distancia, int *pai)
{
    if (origem < 0 || origem >= g->vertices)
        return -1;
    int *fila = malloc((size_t)g->vertices * sizeof *fila);
    if (!fila)
        return -1;
    for (int v = 0; v < g->vertices; v++) {
        distancia[v] = -1;
        if (pai)
            pai[v] = -1;
    }
    int inicio = 0, fim = 0;
    distancia[origem] = 0;
    fila[fim++] = origem;
    while (inicio < fim) {
        int v = fila[inicio++];
        for (const Aresta *a = g->adjacencia[v]; a; a = a->proxima) {
            if (distancia[a->destino] < 0) {
                distancia[a->destino] = distancia[v] + 1;
                if (pai)
                    pai[a->destino] = v;
                fila[fim++] = a->destino;
            }
        }
    }
    free(fila);
    return fim;
}

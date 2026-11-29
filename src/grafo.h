/* Grafo não direcionado em lista de adjacência */
#ifndef GRAFO_H
#define GRAFO_H

typedef struct Grafo Grafo;

Grafo *grafo_criar(int vertices);
void grafo_destruir(Grafo *g);

/* 0 = ligou, 1 = já ligados, -1 = inválido ou sem memória */
int grafo_ligar(Grafo *g, int a, int b);

int grafo_vertices(const Grafo *g);

/* distancia[v] = -1 se inalcançável; pai pode ser NULL */
int grafo_bfs(const Grafo *g, int origem, int *distancia, int *pai);

#endif

/* Árvore AVL genérica */
#ifndef AVL_H
#define AVL_H

#include "generico.h"

typedef struct Avl Avl;

Avl *avl_criar(FuncComparar cmp);
void avl_destruir(Avl *a);
void avl_destruir_liberando(Avl *a, void (*liberar)(void *));

/* 0 = inseriu, 1 = repetido, -1 = sem memória */
int avl_inserir(Avl *a, void *registro);

void *avl_buscar(const Avl *a, const void *alvo, long *comparacoes);

/* 1 = removeu, 0 = não achou */
int avl_remover(Avl *a, const void *alvo);

void avl_em_ordem(const Avl *a, FuncVisitar visitar, void *contexto);

void avl_faixa(const Avl *a, const void *min, const void *max, FuncVisitar visitar, void *contexto);

size_t avl_tamanho(const Avl *a);
int avl_altura(const Avl *a);

/* Confere ordem, alturas e balanço (testes) */
int avl_valida(const Avl *a);

#endif

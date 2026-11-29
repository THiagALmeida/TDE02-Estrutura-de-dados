/* Coleção: CRUD sincronizado entre hash e AVL; guarda cópia dos registros e é a única que os libera */
#ifndef COLECAO_H
#define COLECAO_H

#include "generico.h"

typedef enum {
    COLECAO_OK = 0,
    COLECAO_REPETIDO,
    COLECAO_NAO_ACHOU,
    COLECAO_INVALIDO,
    COLECAO_SEM_MEMORIA
} ResultadoColecao;

typedef struct Colecao Colecao;

Colecao *colecao_criar(size_t tam_registro, FuncChave chave, size_t tam_chave, FuncComparar ordem);
void colecao_destruir(Colecao *c);

ResultadoColecao colecao_inserir(Colecao *c, const void *registro);
const void *colecao_buscar(const Colecao *c, const void *chave);
ResultadoColecao colecao_atualizar(Colecao *c, const void *novo);
ResultadoColecao colecao_remover(Colecao *c, const void *chave);

size_t colecao_tamanho(const Colecao *c);

void colecao_percorrer(const Colecao *c, FuncVisitar visitar, void *contexto);
void colecao_faixa(const Colecao *c, const void *min, const void *max, FuncVisitar visitar, void *contexto);

/* Quem chama libera só o vetor */
const void **colecao_vetor(const Colecao *c, FuncComparar cmp, size_t *quantidade);

size_t colecao_capacidade_hash(const Colecao *c);
int colecao_altura_avl(const Colecao *c);
int colecao_consistente(const Colecao *c);

#endif

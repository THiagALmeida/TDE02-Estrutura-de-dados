/* Tabela hash com encadeamento separado */
#ifndef HASH_H
#define HASH_H

#include "generico.h"

typedef struct TabelaHash TabelaHash;

TabelaHash *hash_criar(FuncChave chave, size_t tam_chave, size_t capacidade_inicial);
void hash_destruir(TabelaHash *t);

/* 0 = inseriu, 1 = repetido, -1 = sem memória */
int hash_inserir(TabelaHash *t, void *registro);

void *hash_buscar(const TabelaHash *t, const void *chave, long *comparacoes);

/* Devolve o registro removido, sem liberá-lo */
void *hash_remover(TabelaHash *t, const void *chave);

size_t hash_tamanho(const TabelaHash *t);
size_t hash_capacidade(const TabelaHash *t);

#endif

/* Busca binária e linear em vetor de ponteiros */
#ifndef BUSCA_H
#define BUSCA_H

#include "generico.h"

long busca_binaria(const void **v, size_t n, const void *alvo, FuncComparar cmp, long *comparacoes);

long busca_linear(const void **v, size_t n, const void *alvo, FuncComparar cmp, long *comparacoes);

#endif

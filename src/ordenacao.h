/* Ordenação de vetores de ponteiros */
#ifndef ORDENACAO_H
#define ORDENACAO_H

#include "generico.h"

int merge_sort(const void **v, size_t n, FuncComparar cmp, long *comparacoes);

void insertion_sort(const void **v, size_t n, FuncComparar cmp, long *comparacoes);

#endif

/* Tipos de função do núcleo genérico (modelo do qsort) */
#ifndef GENERICO_H
#define GENERICO_H

#include <stddef.h>

/* Endereço da chave dentro do registro */
typedef const void *(*FuncChave)(const void *registro);

/* Ordem total: negativo, zero ou positivo */
typedef int (*FuncComparar)(const void *a, const void *b);

typedef void (*FuncVisitar)(const void *registro, void *contexto);

#endif

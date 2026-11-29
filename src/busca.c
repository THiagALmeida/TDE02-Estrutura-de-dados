#include "busca.h"

/* Busca binária em [inicio, fim) */
long busca_binaria(const void **v, size_t n, const void *alvo, FuncComparar cmp, long *comparacoes)
{
    size_t inicio = 0, fim = n;
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        if (comparacoes)
            (*comparacoes)++;
        int c = cmp(alvo, v[meio]);
        if (c == 0)
            return (long)meio;
        if (c > 0)
            inicio = meio + 1;
        else
            fim = meio;
    }
    return -1;
}

/* Busca linear */
long busca_linear(const void **v, size_t n, const void *alvo, FuncComparar cmp, long *comparacoes)
{
    for (size_t i = 0; i < n; i++) {
        if (comparacoes)
            (*comparacoes)++;
        if (cmp(alvo, v[i]) == 0)
            return (long)i;
    }
    return -1;
}

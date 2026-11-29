#include <stdlib.h>
#include <string.h>

#include "ordenacao.h"

/* Intercalação estável */
static void intercalar(const void **v, const void **aux, size_t inicio, size_t meio, size_t fim,
                       FuncComparar cmp, long *comparacoes)
{
    size_t i = inicio, j = meio, k = inicio;
    while (i < meio && j < fim) {
        if (comparacoes)
            (*comparacoes)++;
        if (cmp(v[j], v[i]) < 0)
            aux[k++] = v[j++];
        else
            aux[k++] = v[i++];
    }
    while (i < meio)
        aux[k++] = v[i++];
    while (j < fim)
        aux[k++] = v[j++];
    memcpy(v + inicio, aux + inicio, (fim - inicio) * sizeof *v);
}

static void ordenar(const void **v, const void **aux, size_t inicio, size_t fim,
                    FuncComparar cmp, long *comparacoes)
{
    if (fim - inicio < 2)
        return;
    size_t meio = inicio + (fim - inicio) / 2;
    ordenar(v, aux, inicio, meio, cmp, comparacoes);
    ordenar(v, aux, meio, fim, cmp, comparacoes);
    intercalar(v, aux, inicio, meio, fim, cmp, comparacoes);
}

/* Merge sort, auxiliar alocado uma vez */
int merge_sort(const void **v, size_t n, FuncComparar cmp, long *comparacoes)
{
    if (n < 2)
        return 0;
    const void **aux = malloc(n * sizeof *aux);
    if (!aux)
        return -1;
    ordenar(v, aux, 0, n, cmp, comparacoes);
    free(aux);
    return 0;
}

/* Insertion sort */
void insertion_sort(const void **v, size_t n, FuncComparar cmp, long *comparacoes)
{
    for (size_t i = 1; i < n; i++) {
        const void *atual = v[i];
        size_t j = i;
        while (j > 0) {
            if (comparacoes)
                (*comparacoes)++;
            if (cmp(v[j - 1], atual) <= 0)
                break;
            v[j] = v[j - 1];
            j--;
        }
        v[j] = atual;
    }
}

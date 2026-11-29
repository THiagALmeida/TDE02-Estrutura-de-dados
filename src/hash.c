#include <stdlib.h>
#include <string.h>

#include "hash.h"

/* Nó da lista de cada posição */
typedef struct No {
    void *registro;
    struct No *proximo;
} No;

struct TabelaHash {
    No **posicoes;
    size_t capacidade;
    size_t tamanho;
    FuncChave chave;
    size_t tam_chave;
};

/* Carga máxima 3/4 */
#define CARGA_NUMERADOR 3
#define CARGA_DENOMINADOR 4

/* Função hash FNV-1a 64 bits */
static unsigned long long fnv1a(const void *chave, size_t tam)
{
    const unsigned char *bytes = chave;
    unsigned long long h = 14695981039346656037ULL;
    for (size_t i = 0; i < tam; i++) {
        h ^= bytes[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/* Posição no vetor (capacidade potência de 2) */
static size_t indice(const TabelaHash *t, const void *chave)
{
    return (size_t)(fnv1a(chave, t->tam_chave) & (t->capacidade - 1));
}

TabelaHash *hash_criar(FuncChave chave, size_t tam_chave, size_t capacidade_inicial)
{
    if (!chave || tam_chave == 0)
        return NULL;
    size_t capacidade = 8;
    while (capacidade < capacidade_inicial)
        capacidade *= 2;

    TabelaHash *t = malloc(sizeof *t);
    if (!t)
        return NULL;
    t->posicoes = calloc(capacidade, sizeof *t->posicoes);
    if (!t->posicoes) {
        free(t);
        return NULL;
    }
    t->capacidade = capacidade;
    t->tamanho = 0;
    t->chave = chave;
    t->tam_chave = tam_chave;
    return t;
}

void hash_destruir(TabelaHash *t)
{
    if (!t)
        return;
    for (size_t i = 0; i < t->capacidade; i++) {
        No *n = t->posicoes[i];
        while (n) {
            No *proximo = n->proximo;
            free(n);
            n = proximo;
        }
    }
    free(t->posicoes);
    free(t);
}

/* Rehash: dobra o vetor e redistribui os nós */
static void crescer(TabelaHash *t)
{
    size_t nova_capacidade = t->capacidade * 2;
    No **novas = calloc(nova_capacidade, sizeof *novas);
    if (!novas)
        return;
    size_t antiga = t->capacidade;
    t->capacidade = nova_capacidade;
    for (size_t i = 0; i < antiga; i++) {
        No *n = t->posicoes[i];
        while (n) {
            No *proximo = n->proximo;
            size_t j = indice(t, t->chave(n->registro));
            n->proximo = novas[j];
            novas[j] = n;
            n = proximo;
        }
    }
    free(t->posicoes);
    t->posicoes = novas;
}

/* Inserção no início da lista */
int hash_inserir(TabelaHash *t, void *registro)
{
    if (hash_buscar(t, t->chave(registro), NULL))
        return 1;
    if ((t->tamanho + 1) * CARGA_DENOMINADOR > t->capacidade * CARGA_NUMERADOR)
        crescer(t);

    No *novo = malloc(sizeof *novo);
    if (!novo)
        return -1;
    size_t i = indice(t, t->chave(registro));
    novo->registro = registro;
    novo->proximo = t->posicoes[i];
    t->posicoes[i] = novo;
    t->tamanho++;
    return 0;
}

void *hash_buscar(const TabelaHash *t, const void *chave, long *comparacoes)
{
    for (No *n = t->posicoes[indice(t, chave)]; n; n = n->proximo) {
        if (comparacoes)
            (*comparacoes)++;
        if (memcmp(t->chave(n->registro), chave, t->tam_chave) == 0)
            return n->registro;
    }
    return NULL;
}

/* Remoção com ponteiro para ponteiro */
void *hash_remover(TabelaHash *t, const void *chave)
{
    No **elo = &t->posicoes[indice(t, chave)];
    while (*elo) {
        No *n = *elo;
        if (memcmp(t->chave(n->registro), chave, t->tam_chave) == 0) {
            void *registro = n->registro;
            *elo = n->proximo;
            free(n);
            t->tamanho--;
            return registro;
        }
        elo = &n->proximo;
    }
    return NULL;
}

size_t hash_tamanho(const TabelaHash *t)
{
    return t->tamanho;
}

size_t hash_capacidade(const TabelaHash *t)
{
    return t->capacidade;
}

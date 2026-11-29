#include <stdlib.h>
#include <string.h>

#include "avl.h"
#include "colecao.h"
#include "hash.h"
#include "ordenacao.h"

/* Hash por chave + AVL por ordem */
struct Colecao {
    size_t tam_registro;
    FuncChave chave;
    TabelaHash *por_chave;
    Avl *por_ordem;
};

Colecao *colecao_criar(size_t tam_registro, FuncChave chave, size_t tam_chave, FuncComparar ordem)
{
    if (tam_registro == 0 || !chave || tam_chave == 0 || !ordem)
        return NULL;
    Colecao *c = malloc(sizeof *c);
    if (!c)
        return NULL;
    c->tam_registro = tam_registro;
    c->chave = chave;
    c->por_chave = hash_criar(chave, tam_chave, 16);
    c->por_ordem = avl_criar(ordem);
    if (!c->por_chave || !c->por_ordem) {
        hash_destruir(c->por_chave);
        avl_destruir(c->por_ordem);
        free(c);
        return NULL;
    }
    return c;
}

/* A AVL libera os registros; a hash, só os nós */
void colecao_destruir(Colecao *c)
{
    if (!c)
        return;
    hash_destruir(c->por_chave);
    avl_destruir_liberando(c->por_ordem, free);
    free(c);
}

/* Inserir: entra na hash e na AVL, ou em nenhuma */
ResultadoColecao colecao_inserir(Colecao *c, const void *registro)
{
    if (!registro)
        return COLECAO_INVALIDO;
    if (hash_buscar(c->por_chave, c->chave(registro), NULL))
        return COLECAO_REPETIDO;

    void *copia = malloc(c->tam_registro);
    if (!copia)
        return COLECAO_SEM_MEMORIA;
    memcpy(copia, registro, c->tam_registro);

    if (hash_inserir(c->por_chave, copia) != 0) {
        free(copia);
        return COLECAO_SEM_MEMORIA;
    }
    int r = avl_inserir(c->por_ordem, copia);
    if (r != 0) {
        hash_remover(c->por_chave, c->chave(copia));
        free(copia);
        return r == 1 ? COLECAO_INVALIDO : COLECAO_SEM_MEMORIA;
    }
    return COLECAO_OK;
}

const void *colecao_buscar(const Colecao *c, const void *chave)
{
    return hash_buscar(c->por_chave, chave, NULL);
}

/* Alterar: sai da AVL com o valor antigo e volta com o novo */
ResultadoColecao colecao_atualizar(Colecao *c, const void *novo)
{
    if (!novo)
        return COLECAO_INVALIDO;
    void *atual = hash_buscar(c->por_chave, c->chave(novo), NULL);
    if (!atual)
        return COLECAO_NAO_ACHOU;

    void *antigo = malloc(c->tam_registro);
    if (!antigo)
        return COLECAO_SEM_MEMORIA;
    memcpy(antigo, atual, c->tam_registro);

    avl_remover(c->por_ordem, atual);
    memcpy(atual, novo, c->tam_registro);
    int r = avl_inserir(c->por_ordem, atual);
    if (r != 0) {
        memcpy(atual, antigo, c->tam_registro);
        avl_inserir(c->por_ordem, atual);
        free(antigo);
        return r == 1 ? COLECAO_INVALIDO : COLECAO_SEM_MEMORIA;
    }
    free(antigo);
    return COLECAO_OK;
}

/* Excluir: AVL, hash e depois free */
ResultadoColecao colecao_remover(Colecao *c, const void *chave)
{
    void *registro = hash_buscar(c->por_chave, chave, NULL);
    if (!registro)
        return COLECAO_NAO_ACHOU;
    avl_remover(c->por_ordem, registro);
    hash_remover(c->por_chave, c->chave(registro));
    free(registro);
    return COLECAO_OK;
}

size_t colecao_tamanho(const Colecao *c)
{
    return hash_tamanho(c->por_chave);
}

void colecao_percorrer(const Colecao *c, FuncVisitar visitar, void *contexto)
{
    avl_em_ordem(c->por_ordem, visitar, contexto);
}

void colecao_faixa(const Colecao *c, const void *min, const void *max, FuncVisitar visitar, void *contexto)
{
    avl_faixa(c->por_ordem, min, max, visitar, contexto);
}

typedef struct {
    const void **itens;
    size_t quantidade;
} Vetor;

static void guardar(const void *registro, void *contexto)
{
    Vetor *v = contexto;
    v->itens[v->quantidade++] = registro;
}

/* Vetor de ponteiros ordenado por merge sort */
const void **colecao_vetor(const Colecao *c, FuncComparar cmp, size_t *quantidade)
{
    *quantidade = 0;
    size_t n = colecao_tamanho(c);
    if (n == 0)
        return NULL;
    Vetor v = { malloc(n * sizeof(const void *)), 0 };
    if (!v.itens)
        return NULL;
    avl_em_ordem(c->por_ordem, guardar, &v);
    if (cmp && merge_sort(v.itens, v.quantidade, cmp, NULL) != 0) {
        free(v.itens);
        return NULL;
    }
    *quantidade = v.quantidade;
    return v.itens;
}

size_t colecao_capacidade_hash(const Colecao *c)
{
    return hash_capacidade(c->por_chave);
}

int colecao_altura_avl(const Colecao *c)
{
    return avl_altura(c->por_ordem);
}

typedef struct {
    const Colecao *colecao;
    int ok;
} Conferencia;

static void conferir(const void *registro, void *contexto)
{
    Conferencia *conf = contexto;
    if (hash_buscar(conf->colecao->por_chave, conf->colecao->chave(registro), NULL) != registro)
        conf->ok = 0;
}

/* Invariante entre hash e AVL (testes) */
int colecao_consistente(const Colecao *c)
{
    if (hash_tamanho(c->por_chave) != avl_tamanho(c->por_ordem) || !avl_valida(c->por_ordem))
        return 0;
    Conferencia conf = { c, 1 };
    avl_em_ordem(c->por_ordem, conferir, &conf);
    return conf.ok;
}

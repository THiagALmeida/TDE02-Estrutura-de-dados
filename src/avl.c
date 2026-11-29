#include <stdlib.h>

#include "avl.h"

/* Nó com altura guardada */
typedef struct NoAvl {
    void *registro;
    struct NoAvl *esquerda;
    struct NoAvl *direita;
    int altura;
} NoAvl;

struct Avl {
    NoAvl *raiz;
    FuncComparar cmp;
    size_t tamanho;
};

static int altura(const NoAvl *n)
{
    return n ? n->altura : 0;
}

static void atualizar_altura(NoAvl *n)
{
    int e = altura(n->esquerda);
    int d = altura(n->direita);
    n->altura = 1 + (e > d ? e : d);
}

/* Rotação simples à direita */
static NoAvl *girar_direita(NoAvl *y)
{
    NoAvl *x = y->esquerda;
    y->esquerda = x->direita;
    x->direita = y;
    atualizar_altura(y);
    atualizar_altura(x);
    return x;
}

/* Rotação simples à esquerda */
static NoAvl *girar_esquerda(NoAvl *x)
{
    NoAvl *y = x->direita;
    x->direita = y->esquerda;
    y->esquerda = x;
    atualizar_altura(x);
    atualizar_altura(y);
    return y;
}

/* Balanceamento: casos LL, RR, LR e RL */
static NoAvl *balancear(NoAvl *n)
{
    atualizar_altura(n);
    int fator = altura(n->esquerda) - altura(n->direita);
    if (fator > 1) {
        if (altura(n->esquerda->esquerda) < altura(n->esquerda->direita))
            n->esquerda = girar_esquerda(n->esquerda);
        return girar_direita(n);
    }
    if (fator < -1) {
        if (altura(n->direita->direita) < altura(n->direita->esquerda))
            n->direita = girar_direita(n->direita);
        return girar_esquerda(n);
    }
    return n;
}

Avl *avl_criar(FuncComparar cmp)
{
    if (!cmp)
        return NULL;
    Avl *a = malloc(sizeof *a);
    if (!a)
        return NULL;
    a->raiz = NULL;
    a->cmp = cmp;
    a->tamanho = 0;
    return a;
}

/* Liberação em pós-ordem */
static void liberar_nos(NoAvl *n, void (*liberar)(void *))
{
    if (!n)
        return;
    liberar_nos(n->esquerda, liberar);
    liberar_nos(n->direita, liberar);
    if (liberar)
        liberar(n->registro);
    free(n);
}

void avl_destruir(Avl *a)
{
    avl_destruir_liberando(a, NULL);
}

void avl_destruir_liberando(Avl *a, void (*liberar)(void *))
{
    if (!a)
        return;
    liberar_nos(a->raiz, liberar);
    free(a);
}

/* Inserção recursiva com rebalanceamento */
static NoAvl *inserir(const Avl *a, NoAvl *n, void *registro, int *status)
{
    if (!n) {
        NoAvl *novo = malloc(sizeof *novo);
        if (!novo) {
            *status = -1;
            return NULL;
        }
        novo->registro = registro;
        novo->esquerda = novo->direita = NULL;
        novo->altura = 1;
        *status = 0;
        return novo;
    }
    int c = a->cmp(registro, n->registro);
    if (c == 0) {
        *status = 1;
        return n;
    }
    NoAvl *filho = inserir(a, c < 0 ? n->esquerda : n->direita, registro, status);
    if (*status != 0)
        return n;
    if (c < 0)
        n->esquerda = filho;
    else
        n->direita = filho;
    return balancear(n);
}

int avl_inserir(Avl *a, void *registro)
{
    int status = 0;
    NoAvl *raiz = inserir(a, a->raiz, registro, &status);
    if (status == 0) {
        a->raiz = raiz;
        a->tamanho++;
    }
    return status;
}

void *avl_buscar(const Avl *a, const void *alvo, long *comparacoes)
{
    NoAvl *n = a->raiz;
    while (n) {
        if (comparacoes)
            (*comparacoes)++;
        int c = a->cmp(alvo, n->registro);
        if (c == 0)
            return n->registro;
        n = c < 0 ? n->esquerda : n->direita;
    }
    return NULL;
}

/* Remoção: nó com dois filhos troca pelo sucessor */
static NoAvl *remover(const Avl *a, NoAvl *n, const void *alvo, int *achou)
{
    if (!n)
        return NULL;
    int c = a->cmp(alvo, n->registro);
    if (c < 0) {
        n->esquerda = remover(a, n->esquerda, alvo, achou);
    } else if (c > 0) {
        n->direita = remover(a, n->direita, alvo, achou);
    } else {
        *achou = 1;
        if (!n->esquerda || !n->direita) {
            NoAvl *filho = n->esquerda ? n->esquerda : n->direita;
            free(n);
            return filho;
        }
        NoAvl *sucessor = n->direita;
        while (sucessor->esquerda)
            sucessor = sucessor->esquerda;
        n->registro = sucessor->registro;
        n->direita = remover(a, n->direita, sucessor->registro, achou);
    }
    return balancear(n);
}

int avl_remover(Avl *a, const void *alvo)
{
    int achou = 0;
    a->raiz = remover(a, a->raiz, alvo, &achou);
    if (achou)
        a->tamanho--;
    return achou;
}

/* Percurso em ordem */
static void em_ordem(const NoAvl *n, FuncVisitar visitar, void *contexto)
{
    if (!n)
        return;
    em_ordem(n->esquerda, visitar, contexto);
    visitar(n->registro, contexto);
    em_ordem(n->direita, visitar, contexto);
}

void avl_em_ordem(const Avl *a, FuncVisitar visitar, void *contexto)
{
    em_ordem(a->raiz, visitar, contexto);
}

/* Consulta por faixa [min, max] com poda */
static void faixa(const Avl *a, const NoAvl *n, const void *min, const void *max,
                  FuncVisitar visitar, void *contexto)
{
    if (!n)
        return;
    int acima_do_min = a->cmp(n->registro, min) >= 0;
    int abaixo_do_max = a->cmp(n->registro, max) <= 0;
    if (acima_do_min)
        faixa(a, n->esquerda, min, max, visitar, contexto);
    if (acima_do_min && abaixo_do_max)
        visitar(n->registro, contexto);
    if (abaixo_do_max)
        faixa(a, n->direita, min, max, visitar, contexto);
}

void avl_faixa(const Avl *a, const void *min, const void *max, FuncVisitar visitar, void *contexto)
{
    faixa(a, a->raiz, min, max, visitar, contexto);
}

size_t avl_tamanho(const Avl *a)
{
    return a->tamanho;
}

int avl_altura(const Avl *a)
{
    return altura(a->raiz);
}

/* Validação usada nos testes */
static int validar(const Avl *a, const NoAvl *n, const void *min, const void *max)
{
    if (!n)
        return 0;
    if (min && a->cmp(n->registro, min) <= 0)
        return -1;
    if (max && a->cmp(n->registro, max) >= 0)
        return -1;
    int e = validar(a, n->esquerda, min, n->registro);
    int d = validar(a, n->direita, n->registro, max);
    if (e < 0 || d < 0 || e - d > 1 || d - e > 1)
        return -1;
    int h = 1 + (e > d ? e : d);
    return h == n->altura ? h : -1;
}

int avl_valida(const Avl *a)
{
    return validar(a, a->raiz, NULL, NULL) >= 0;
}

/* Testes automáticos (rodar com AddressSanitizer) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../src/avl.h"
#include "../src/bairros.h"
#include "../src/busca.h"
#include "../src/colecao.h"
#include "../src/grafo.h"
#include "../src/hash.h"
#include "../src/ordenacao.h"
#include "../src/pedido.h"

static int total, falhas;

#define VERIFICAR(condicao)                                                         \
    do {                                                                            \
        total++;                                                                    \
        if (!(condicao)) {                                                          \
            falhas++;                                                               \
            printf("  FALHOU (linha %d): %s\n", __LINE__, #condicao);               \
        }                                                                           \
    } while (0)

static unsigned long long estado = 12345;
static unsigned sortear(void)
{
    estado = estado * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(estado >> 33);
}

static void testar_hash(void)
{
    printf("hash\n");
    enum { N = 5000 };
    Pedido *v = malloc(N * sizeof *v);
    TabelaHash *t = hash_criar(pedido_chave, sizeof(int), 8);
    VERIFICAR(v && t);
    if (!v || !t)
        return;
    for (int i = 0; i < N; i++)
        pedido_preencher(&v[i], i * 7 + 1, "x", 0, 100, 20261128);
    for (int i = 0; i < N; i++)
        VERIFICAR(hash_inserir(t, &v[i]) == 0);
    VERIFICAR(hash_tamanho(t) == N);
    VERIFICAR(hash_capacidade(t) >= 8192);
    VERIFICAR(hash_tamanho(t) * 4 <= hash_capacidade(t) * 3);
    VERIFICAR(hash_inserir(t, &v[10]) == 1);

    int achados = 0;
    for (int i = 0; i < N; i++) {
        int id = i * 7 + 1;
        achados += hash_buscar(t, &id, NULL) == &v[i];
    }
    VERIFICAR(achados == N);
    int ausente = 2;
    VERIFICAR(hash_buscar(t, &ausente, NULL) == NULL);

    for (int i = 0; i < N; i += 2) {
        int id = i * 7 + 1;
        VERIFICAR(hash_remover(t, &id) == &v[i]);
    }
    int id0 = 1;
    VERIFICAR(hash_remover(t, &id0) == NULL);
    VERIFICAR(hash_tamanho(t) == N / 2);
    int id1 = 8;
    VERIFICAR(hash_buscar(t, &id1, NULL) == &v[1]);
    hash_destruir(t);
    free(v);
}

static int ids_crescentes(const Avl *a);

typedef struct {
    int ultimo;
    int ok;
    int contados;
} Ordem;

static void conferir_ordem(const void *r, void *ctx)
{
    Ordem *o = ctx;
    const Pedido *p = r;
    if (p->id <= o->ultimo)
        o->ok = 0;
    o->ultimo = p->id;
    o->contados++;
}

static int ids_crescentes(const Avl *a)
{
    Ordem o = { 0, 1, 0 };
    avl_em_ordem(a, conferir_ordem, &o);
    return o.ok && (size_t)o.contados == avl_tamanho(a);
}

static void testar_avl(void)
{
    printf("avl\n");
    enum { N = 4096 };
    Pedido *v = malloc(N * sizeof *v);
    Avl *a = avl_criar(pedido_cmp_id);
    VERIFICAR(v && a);
    if (!v || !a)
        return;
    for (int i = 0; i < N; i++) {
        pedido_preencher(&v[i], i + 1, "x", 0, 100, 20261128);
        VERIFICAR(avl_inserir(a, &v[i]) == 0);
    }
    VERIFICAR(avl_valida(a));
    VERIFICAR(avl_altura(a) <= 18);
    VERIFICAR(ids_crescentes(a));
    VERIFICAR(avl_inserir(a, &v[0]) == 1);

    Pedido alvo;
    pedido_preencher(&alvo, 2000, "", 0, 0, 0);
    VERIFICAR(avl_buscar(a, &alvo, NULL) == &v[1999]);

    int removidos = 0;
    for (int k = 0; k < N; k++) {
        int i = (int)(sortear() % N);
        pedido_preencher(&alvo, i + 1, "", 0, 0, 0);
        if (avl_buscar(a, &alvo, NULL)) {
            VERIFICAR(avl_remover(a, &alvo) == 1);
            removidos++;
        }
        if (k % 512 == 0)
            VERIFICAR(avl_valida(a));
    }
    VERIFICAR(avl_valida(a));
    VERIFICAR(avl_tamanho(a) == (size_t)(N - removidos));
    VERIFICAR(ids_crescentes(a));
    pedido_preencher(&alvo, N + 10, "", 0, 0, 0);
    VERIFICAR(avl_remover(a, &alvo) == 0);
    avl_destruir(a);
    free(v);
}

static void contar(const void *r, void *ctx)
{
    (void)r;
    (*(int *)ctx)++;
}

static void testar_colecao_pedidos(void)
{
    printf("colecao (Pedido)\n");
    Colecao *c = colecao_criar(sizeof(Pedido), pedido_chave, sizeof(int), pedido_cmp_valor);
    VERIFICAR(c != NULL);
    if (!c)
        return;
    Pedido p;
    for (int i = 1; i <= 300; i++) {
        pedido_preencher(&p, i, "cliente", i % TOTAL_BAIRROS, (int)(sortear() % 5000) + 100, 20261128);
        VERIFICAR(colecao_inserir(c, &p) == COLECAO_OK);
    }
    pedido_preencher(&p, 10, "outro", 0, 999, 20261128);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_REPETIDO);
    VERIFICAR(colecao_tamanho(c) == 300);
    VERIFICAR(colecao_consistente(c));

    pedido_preencher(&p, 301, "Original", 0, 1234, 20261128);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_OK);
    strcpy(p.cliente, "Mudado");
    int id = 301;
    const Pedido *guardado = colecao_buscar(c, &id);
    VERIFICAR(guardado && strcmp(guardado->cliente, "Original") == 0);

    Pedido alterado = *guardado;
    alterado.valor = 999999;
    VERIFICAR(colecao_atualizar(c, &alterado) == COLECAO_OK);
    VERIFICAR(colecao_consistente(c));
    size_t n;
    const void **v = colecao_vetor(c, NULL, &n);
    VERIFICAR(v && n == 301 && ((const Pedido *)v[n - 1])->id == 301);
    free(v);
    pedido_preencher(&alterado, 9999, "", 0, 1, 20261128);
    VERIFICAR(colecao_atualizar(c, &alterado) == COLECAO_NAO_ACHOU);

    for (int i = 1; i <= 300; i += 3)
        VERIFICAR(colecao_remover(c, &i) == COLECAO_OK);
    id = 1;
    VERIFICAR(colecao_remover(c, &id) == COLECAO_NAO_ACHOU);
    VERIFICAR(colecao_buscar(c, &id) == NULL);
    VERIFICAR(colecao_tamanho(c) == 201);
    VERIFICAR(colecao_consistente(c));
    int contados = 0;
    colecao_percorrer(c, contar, &contados);
    VERIFICAR(contados == 201);

    Pedido min, max;
    pedido_preencher(&min, -2147483647 - 1, "", 0, 1000, 0);
    pedido_preencher(&max, 2147483647, "", 0, 2000, 0);
    int na_faixa = 0, esperado = 0;
    colecao_faixa(c, &min, &max, contar, &na_faixa);
    v = colecao_vetor(c, NULL, &n);
    for (size_t i = 0; v && i < n; i++) {
        int valor = ((const Pedido *)v[i])->valor;
        esperado += valor >= 1000 && valor <= 2000;
    }
    free(v);
    VERIFICAR(na_faixa == esperado && esperado > 0);

    v = colecao_vetor(c, pedido_cmp_data, &n);
    Pedido alvo;
    pedido_preencher(&alvo, 0, "", 0, 0, 20261128);
    VERIFICAR(v && busca_binaria(v, n, &alvo, pedido_cmp_so_data, NULL) >= 0);
    alvo.data = 20261231;
    VERIFICAR(v && busca_binaria(v, n, &alvo, pedido_cmp_so_data, NULL) == -1);
    free(v);
    colecao_destruir(c);
}

typedef struct {
    char codigo[8];
    char nome[24];
    int estoque;
} Produto;

static const void *produto_chave(const void *r)
{
    return ((const Produto *)r)->codigo;
}

static int produto_cmp_nome(const void *a, const void *b)
{
    const Produto *x = a, *y = b;
    int c = strcmp(x->nome, y->nome);
    return c ? c : memcmp(x->codigo, y->codigo, sizeof x->codigo);
}

static void produto(Produto *p, const char *codigo, const char *nome, int estoque)
{
    memset(p, 0, sizeof *p);
    snprintf(p->codigo, sizeof p->codigo, "%s", codigo);
    snprintf(p->nome, sizeof p->nome, "%s", nome);
    p->estoque = estoque;
}

typedef struct {
    char nomes[4][24];
    int n;
} Nomes;

static void guardar_nome(const void *r, void *ctx)
{
    Nomes *n = ctx;
    if (n->n < 4)
        snprintf(n->nomes[n->n], sizeof n->nomes[0], "%s", ((const Produto *)r)->nome);
    n->n++;
}

static void testar_colecao_produtos(void)
{
    printf("colecao (Produto, chave texto)\n");
    Colecao *c = colecao_criar(sizeof(Produto), produto_chave, 8, produto_cmp_nome);
    VERIFICAR(c != NULL);
    if (!c)
        return;
    Produto p;
    produto(&p, "X-BURG", "X-burguer", 10);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_OK);
    produto(&p, "ACAI", "Açaí 500 ml", 4);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_OK);
    produto(&p, "SUCO", "Suco de cajá", 7);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_OK);
    produto(&p, "ACAI", "Outro", 1);
    VERIFICAR(colecao_inserir(c, &p) == COLECAO_REPETIDO);

    char chave[8] = { 0 };
    snprintf(chave, sizeof chave, "SUCO");
    const Produto *s = colecao_buscar(c, chave);
    VERIFICAR(s && s->estoque == 7);

    Nomes nomes = { { { 0 } }, 0 };
    colecao_percorrer(c, guardar_nome, &nomes);
    VERIFICAR(nomes.n == 3);
    VERIFICAR(strcmp(nomes.nomes[0], "Açaí 500 ml") == 0 && strcmp(nomes.nomes[2], "X-burguer") == 0);
    VERIFICAR(colecao_remover(c, chave) == COLECAO_OK);
    VERIFICAR(colecao_tamanho(c) == 2 && colecao_consistente(c));
    colecao_destruir(c);
}

static int cmp_int_ptr(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void testar_ordenacao_e_busca(void)
{
    printf("ordenacao e busca\n");
    enum { N = 2000 };
    int *valores = malloc(N * sizeof *valores);
    const void **a = malloc(N * sizeof *a);
    const void **b = malloc(N * sizeof *b);
    VERIFICAR(valores && a && b);
    if (!valores || !a || !b)
        goto fim;
    for (int i = 0; i < N; i++) {
        valores[i] = (int)(sortear() % 100);
        a[i] = b[i] = &valores[i];
    }
    VERIFICAR(merge_sort(a, N, cmp_int_ptr, NULL) == 0);
    insertion_sort(b, N, cmp_int_ptr, NULL);
    int ordenado = 1, estavel = 1, iguais = 1;
    for (int i = 1; i < N; i++) {
        if (cmp_int_ptr(a[i - 1], a[i]) > 0)
            ordenado = 0;
        if (cmp_int_ptr(a[i - 1], a[i]) == 0 && a[i - 1] > a[i])
            estavel = 0;
    }
    for (int i = 0; i < N; i++)
        if (a[i] != b[i])
            iguais = 0;
    VERIFICAR(ordenado);
    VERIFICAR(estavel);
    VERIFICAR(iguais);

    int alvo = 50, ausente = 100;
    long i = busca_binaria(a, N, &alvo, cmp_int_ptr, NULL);
    VERIFICAR(i >= 0 && *(const int *)a[i] == 50);
    VERIFICAR(busca_binaria(a, N, &ausente, cmp_int_ptr, NULL) == -1);
    VERIFICAR(busca_linear(b, N, &ausente, cmp_int_ptr, NULL) == -1);
    VERIFICAR(busca_binaria(a, 0, &alvo, cmp_int_ptr, NULL) == -1);
    long comp = 0;
    busca_binaria(a, N, &ausente, cmp_int_ptr, &comp);
    VERIFICAR(comp <= 11);
    VERIFICAR(merge_sort(a, 0, cmp_int_ptr, NULL) == 0);
fim:
    free(b);
    free(a);
    free(valores);
}

static void testar_grafo(void)
{
    printf("grafo\n");
    Grafo *g = bairros_montar_grafo();
    VERIFICAR(g != NULL);
    if (!g)
        return;
    int dist[TOTAL_BAIRROS], pai[TOTAL_BAIRROS];
    VERIFICAR(grafo_bfs(g, 0, dist, pai) == TOTAL_BAIRROS);
    VERIFICAR(dist[0] == 0 && dist[1] == 1 && dist[2] == 2);
    VERIFICAR(pai[2] == 1 && pai[1] == 0);
    VERIFICAR(grafo_ligar(g, 0, 1) == 1);
    VERIFICAR(grafo_ligar(g, 0, 0) == -1);
    VERIFICAR(grafo_ligar(g, 0, 99) == -1);
    VERIFICAR(grafo_bfs(g, 99, dist, NULL) == -1);
    grafo_destruir(g);

    Grafo *h = grafo_criar(3);
    VERIFICAR(h && grafo_ligar(h, 0, 1) == 0);
    int d3[3];
    VERIFICAR(h && grafo_bfs(h, 0, d3, NULL) == 2 && d3[2] == -1);
    grafo_destruir(h);
}

static void testar_datas(void)
{
    printf("datas\n");
    VERIFICAR(pedido_data_valida(20261128));
    VERIFICAR(pedido_data_valida(20240229));
    VERIFICAR(!pedido_data_valida(20260229));
    VERIFICAR(!pedido_data_valida(20261131));
    VERIFICAR(!pedido_data_valida(20261300));
}

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    testar_hash();
    testar_avl();
    testar_colecao_pedidos();
    testar_colecao_produtos();
    testar_ordenacao_e_busca();
    testar_grafo();
    testar_datas();
    printf("\n%d verificações, %d falhas\n", total, falhas);
    return falhas ? 1 : 0;
}

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "bairros.h"
#include "busca.h"
#include "delivery.h"
#include "pedido.h"

int delivery_iniciar(Delivery *d)
{
    d->pedidos = colecao_criar(sizeof(Pedido), pedido_chave, sizeof(int), pedido_cmp_valor);
    d->mapa = bairros_montar_grafo();
    if (!d->pedidos || !d->mapa) {
        delivery_encerrar(d);
        return -1;
    }
    return 0;
}

void delivery_encerrar(Delivery *d)
{
    colecao_destruir(d->pedidos);
    grafo_destruir(d->mapa);
    d->pedidos = NULL;
    d->mapa = NULL;
}

/* Pedidos de exemplo (clientes fictícios) */
int delivery_carregar_exemplos(Delivery *d)
{
    static const struct {
        int id;
        const char *cliente;
        int bairro, valor, data;
    } EXEMPLOS[] = {
        { 1, "Ana", 0, 3590, 20261128 },     { 2, "Bruno", 2, 2250, 20261128 },
        { 3, "Carla", 4, 5800, 20261127 },   { 4, "Diego", 6, 1890, 20261128 },
        { 5, "Elisa", 9, 4200, 20261126 },   { 6, "Fábio", 1, 2990, 20261127 },
        { 7, "Gabriela", 3, 7350, 20261128 }, { 8, "Hugo", 8, 2600, 20261129 },
        { 9, "Iara", 5, 3120, 20261127 },    { 10, "João", 7, 4890, 20261129 },
        { 11, "Kelly", 0, 1500, 20261126 },  { 12, "Lucas", 2, 6400, 20261129 },
    };
    for (size_t i = 0; i < sizeof EXEMPLOS / sizeof EXEMPLOS[0]; i++) {
        Pedido p;
        pedido_preencher(&p, EXEMPLOS[i].id, EXEMPLOS[i].cliente, EXEMPLOS[i].bairro,
                         EXEMPLOS[i].valor, EXEMPLOS[i].data);
        if (colecao_inserir(d->pedidos, &p) == COLECAO_SEM_MEMORIA)
            return -1;
    }
    return 0;
}

static void imprimir(const void *registro, void *contexto)
{
    int *contador = contexto;
    pedido_imprimir(registro);
    if (contador)
        (*contador)++;
}

void delivery_listar_por_valor(const Delivery *d)
{
    printf("Pedidos do menor para o maior valor (AVL em ordem):\n");
    int n = 0;
    colecao_percorrer(d->pedidos, imprimir, &n);
    if (n == 0)
        printf("  nenhum pedido\n");
}

/* Faixa de valor na AVL */
void delivery_listar_faixa(const Delivery *d, int valor_min, int valor_max)
{
    Pedido min, max;
    pedido_preencher(&min, INT_MIN, "", 0, valor_min, 0);
    pedido_preencher(&max, INT_MAX, "", 0, valor_max, 0);
    printf("Pedidos de R$ %d,%02d a R$ %d,%02d (consulta por faixa na AVL):\n",
           valor_min / 100, valor_min % 100, valor_max / 100, valor_max % 100);
    int n = 0;
    colecao_faixa(d->pedidos, &min, &max, imprimir, &n);
    if (n == 0)
        printf("  nenhum pedido nessa faixa\n");
}

/* Merge sort por data + busca binária */
void delivery_pedidos_do_dia(const Delivery *d, int data)
{
    size_t n;
    const void **v = colecao_vetor(d->pedidos, pedido_cmp_data, &n);
    printf("Pedidos de %02d/%02d/%04d (merge sort por data + busca binária):\n",
           data % 100, data / 100 % 100, data / 10000);
    if (!v) {
        printf("  nenhum pedido\n");
        return;
    }
    Pedido alvo;
    pedido_preencher(&alvo, 0, "", 0, 0, data);
    long comparacoes = 0;
    long i = busca_binaria(v, n, &alvo, pedido_cmp_so_data, &comparacoes);
    if (i < 0) {
        printf("  nenhum pedido nesse dia (%ld comparações)\n", comparacoes);
        free(v);
        return;
    }
    size_t primeiro = (size_t)i;
    while (primeiro > 0 && pedido_cmp_so_data(v[primeiro - 1], &alvo) == 0)
        primeiro--;
    for (size_t j = primeiro; j < n && pedido_cmp_so_data(v[j], &alvo) == 0; j++)
        pedido_imprimir(v[j]);
    printf("  (busca binária: %ld comparações em %zu pedidos)\n", comparacoes, n);
    free(v);
}

typedef struct {
    const int *distancia;
    int max_saltos;
    int achados;
} Proximidade;

static void imprimir_se_perto(const void *registro, void *contexto)
{
    Proximidade *p = contexto;
    const Pedido *pedido = registro;
    int dist = p->distancia[pedido->bairro];
    if (dist >= 0 && dist <= p->max_saltos) {
        printf("  [%d bairro(s) de distância]", dist);
        pedido_imprimir(pedido);
        p->achados++;
    }
}

/* BFS a partir do bairro */
void delivery_pedidos_proximos(const Delivery *d, int bairro, int max_saltos)
{
    int distancia[TOTAL_BAIRROS];
    if (grafo_bfs(d->mapa, bairro, distancia, NULL) < 0) {
        printf("Bairro inválido.\n");
        return;
    }
    printf("Pedidos a até %d bairro(s) de %s (BFS no grafo de bairros):\n", max_saltos,
           bairro_nome(bairro));
    Proximidade p = { distancia, max_saltos, 0 };
    colecao_percorrer(d->pedidos, imprimir_se_perto, &p);
    if (p.achados == 0)
        printf("  nenhum pedido por perto\n");
}

/* Rota pelo vetor pai da BFS */
void delivery_rota(const Delivery *d, int origem, int destino)
{
    int distancia[TOTAL_BAIRROS], pai[TOTAL_BAIRROS];
    if (destino < 0 || destino >= TOTAL_BAIRROS || grafo_bfs(d->mapa, origem, distancia, pai) < 0) {
        printf("Bairro inválido.\n");
        return;
    }
    if (distancia[destino] < 0) {
        printf("Não há caminho de %s até %s.\n", bairro_nome(origem), bairro_nome(destino));
        return;
    }
    int caminho[TOTAL_BAIRROS], n = 0;
    for (int v = destino; v != -1; v = pai[v])
        caminho[n++] = v;
    printf("Rota de %s até %s (%d bairro(s), BFS):\n  ", bairro_nome(origem),
           bairro_nome(destino), distancia[destino]);
    for (int i = n - 1; i >= 0; i--)
        printf("%s%s", bairro_nome(caminho[i]), i ? " -> " : "\n");
}

const char *delivery_mensagem(ResultadoColecao r)
{
    switch (r) {
    case COLECAO_OK:
        return "feito";
    case COLECAO_REPETIDO:
        return "já existe pedido com esse id";
    case COLECAO_NAO_ACHOU:
        return "pedido não encontrado";
    case COLECAO_INVALIDO:
        return "dados inválidos";
    case COLECAO_SEM_MEMORIA:
        return "sem memória";
    }
    return "erro desconhecido";
}

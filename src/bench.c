#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "avl.h"
#include "bench.h"
#include "busca.h"
#include "hash.h"
#include "ordenacao.h"
#include "pedido.h"

/* Gerador LCG 64 bits com semente fixa */
static unsigned long long estado;

static void semear(unsigned long long semente)
{
    estado = semente;
}

static unsigned sortear(void)
{
    estado = estado * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(estado >> 33);
}

static double agora_us(void)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static int log2_teto(size_t n)
{
    int k = 0;
    while (((size_t)1 << k) < n)
        k++;
    return k;
}

/* Pedidos com ids embaralhados (Fisher-Yates) */
static Pedido *gerar_pedidos(size_t n)
{
    Pedido *v = malloc(n * sizeof *v);
    if (!v)
        return NULL;
    for (size_t i = 0; i < n; i++)
        pedido_preencher(&v[i], (int)(i + 1), "cliente", (int)(sortear() % 10),
                         1000 + (int)(sortear() % 9000), 20261101 + (int)(sortear() % 30));
    for (size_t i = n - 1; i > 0; i--) {
        size_t j = sortear() % (i + 1);
        int id = v[i].id;
        v[i].id = v[j].id;
        v[j].id = id;
    }
    return v;
}

/* Busca por id: hash x AVL x binária x linear */
static void bench_busca(size_t n)
{
    semear(42);
    Pedido *pedidos = gerar_pedidos(n);
    const void **desordenado = malloc(n * sizeof *desordenado);
    const void **ordenado = malloc(n * sizeof *ordenado);
    TabelaHash *hash = hash_criar(pedido_chave, sizeof(int), 16);
    Avl *avl = avl_criar(pedido_cmp_id);
    if (!pedidos || !desordenado || !ordenado || !hash || !avl) {
        printf("sem memória para n = %zu\n", n);
        goto fim;
    }
    for (size_t i = 0; i < n; i++) {
        desordenado[i] = ordenado[i] = &pedidos[i];
        hash_inserir(hash, &pedidos[i]);
        avl_inserir(avl, &pedidos[i]);
    }
    merge_sort(ordenado, n, pedido_cmp_id, NULL);

    const int consultas = 20000;
    int consultas_linear = n >= 100000 ? 100 : 2000;
    long comp[4] = { 0, 0, 0, 0 };
    double tempo[4];
    Pedido alvo;
    pedido_preencher(&alvo, 0, "", 0, 0, 0);

    for (int estrutura = 0; estrutura < 4; estrutura++) {
        int total = estrutura == 3 ? consultas_linear : consultas;
        semear(7);
        double inicio = agora_us();
        for (int q = 0; q < total; q++) {
            alvo.id = (int)(q % 2 == 0 ? 1 + sortear() % n : n + 1 + sortear() % n);
            if (estrutura == 0)
                hash_buscar(hash, &alvo.id, &comp[0]);
            else if (estrutura == 1)
                avl_buscar(avl, &alvo, &comp[1]);
            else if (estrutura == 2)
                busca_binaria(ordenado, n, &alvo, pedido_cmp_id, &comp[2]);
            else
                busca_linear(desordenado, n, &alvo, pedido_cmp_id, &comp[3]);
        }
        tempo[estrutura] = (agora_us() - inicio) / total;
    }
    printf("| %9zu | %6.2f | %6.2f | %6.2f | %11.1f | %6.3f | %6.3f | %6.3f | %9.2f | %3d / %2d | %.2f |\n",
           n, (double)comp[0] / consultas, (double)comp[1] / consultas,
           (double)comp[2] / consultas, (double)comp[3] / consultas_linear, tempo[0], tempo[1],
           tempo[2], tempo[3], avl_altura(avl), log2_teto(n),
           (double)hash_tamanho(hash) / (double)hash_capacidade(hash));
fim:
    hash_destruir(hash);
    avl_destruir(avl);
    free(ordenado);
    free(desordenado);
    free(pedidos);
}

/* Ordenação: merge x insertion */
static void bench_ordenacao(size_t n)
{
    semear(99);
    Pedido *pedidos = gerar_pedidos(n);
    const void **a = malloc(n * sizeof *a);
    const void **b = malloc(n * sizeof *b);
    if (!pedidos || !a || !b) {
        printf("sem memória para n = %zu\n", n);
        goto fim;
    }
    for (size_t i = 0; i < n; i++)
        a[i] = b[i] = &pedidos[i];

    long comp_merge = 0, comp_insercao = 0;
    double inicio = agora_us();
    merge_sort(a, n, pedido_cmp_valor, &comp_merge);
    double ms_merge = (agora_us() - inicio) / 1000;

    if (n <= 50000) {
        inicio = agora_us();
        insertion_sort(b, n, pedido_cmp_valor, &comp_insercao);
        double ms_insercao = (agora_us() - inicio) / 1000;
        int iguais = 1;
        for (size_t i = 0; i < n; i++)
            if (a[i] != b[i])
                iguais = 0;
        printf("| %9zu | %13ld | %10.2f | %15ld | %10.2f | %s |\n", n, comp_merge, ms_merge,
               comp_insercao, ms_insercao, iguais ? "sim" : "NÃO");
    } else {
        printf("| %9zu | %13ld | %10.2f | %15s | %10s | %s |\n", n, comp_merge, ms_merge,
               "não rodado", "-", "-");
    }
fim:
    free(b);
    free(a);
    free(pedidos);
}

void bench_rodar(void)
{
    static const size_t tamanhos_busca[] = { 1000, 10000, 100000, 1000000 };
    static const size_t tamanhos_ordenacao[] = { 1000, 10000, 50000, 1000000 };

    printf("Busca por id: comparações médias e microssegundos por consulta\n");
    printf("(metade das consultas existe; sementes fixas 42 e 7)\n\n");
    printf("| n | comp hash | comp AVL | comp binária | comp linear | us hash | us AVL | us binária | us linear | altura AVL / log2 n | carga hash |\n");
    printf("|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|\n");
    for (size_t i = 0; i < sizeof tamanhos_busca / sizeof tamanhos_busca[0]; i++)
        bench_busca(tamanhos_busca[i]);

    printf("\nOrdenação por valor: comparações e milissegundos (semente 99)\n\n");
    printf("| n | comp merge | ms merge | comp insertion | ms insertion | mesmo resultado |\n");
    printf("|---:|---:|---:|---:|---:|:---:|\n");
    for (size_t i = 0; i < sizeof tamanhos_ordenacao / sizeof tamanhos_ordenacao[0]; i++)
        bench_ordenacao(tamanhos_ordenacao[i]);
}

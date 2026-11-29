/* Uso: delivery | delivery --demo | delivery --bench */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "bairros.h"
#include "bench.h"
#include "delivery.h"
#include "pedido.h"

/* Leitura de linha (fgets) */
static int ler_linha(const char *rotulo, char *saida, size_t tamanho)
{
    printf("%s", rotulo);
    fflush(stdout);
    if (!fgets(saida, (int)tamanho, stdin))
        return 0;
    size_t n = strcspn(saida, "\n");
    if (saida[n] != '\n' && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    saida[n] = '\0';
    while (n > 0 && (saida[n - 1] == '\r' || saida[n - 1] == ' ' || saida[n - 1] == '\t'))
        saida[--n] = '\0';
    size_t inicio = 0;
    if ((unsigned char)saida[0] == 0xEF && (unsigned char)saida[1] == 0xBB && (unsigned char)saida[2] == 0xBF)
        inicio = 3;
    while (saida[inicio] == ' ' || saida[inicio] == '\t')
        inicio++;
    memmove(saida, saida + inicio, strlen(saida + inicio) + 1);
    return 1;
}

/* Inteiro validado (strtol) */
static int ler_inteiro(const char *rotulo, long minimo, long maximo, long *saida)
{
    char linha[64];
    for (;;) {
        if (!ler_linha(rotulo, linha, sizeof linha))
            return 0;
        char *fim;
        errno = 0;
        long valor = strtol(linha, &fim, 10);
        if (fim != linha && *fim == '\0' && errno == 0 && valor >= minimo && valor <= maximo) {
            *saida = valor;
            return 1;
        }
        printf("  Digite um número entre %ld e %ld.\n", minimo, maximo);
    }
}

/* Reais para centavos */
static int ler_reais(const char *rotulo, int *centavos)
{
    char linha[64];
    for (;;) {
        if (!ler_linha(rotulo, linha, sizeof linha))
            return 0;
        char *fim;
        long reais = strtol(linha, &fim, 10);
        long frac = 0;
        int ok = fim != linha && reais >= 0 && reais <= 100000;
        if (ok && (*fim == ',' || *fim == '.')) {
            char *p = fim + 1;
            int casas = 0;
            while (*p >= '0' && *p <= '9' && casas < 2) {
                frac = frac * 10 + (*p - '0');
                p++;
                casas++;
            }
            if (casas == 1)
                frac *= 10;
            ok = casas > 0 && *p == '\0';
        } else if (ok) {
            ok = *fim == '\0';
        }
        if (ok) {
            *centavos = (int)(reais * 100 + frac);
            return 1;
        }
        printf("  Valor inválido. Exemplo: 25,90\n");
    }
}

static int ler_bairro(const char *rotulo, int *bairro)
{
    bairros_listar();
    long b;
    if (!ler_inteiro(rotulo, 0, TOTAL_BAIRROS - 1, &b))
        return 0;
    *bairro = (int)b;
    return 1;
}

static int ler_data(const char *rotulo, int *data)
{
    long d;
    for (;;) {
        if (!ler_inteiro(rotulo, 20000101, 21001231, &d))
            return 0;
        if (pedido_data_valida((int)d)) {
            *data = (int)d;
            return 1;
        }
        printf("  Data inexistente.\n");
    }
}

static int ler_campos(Pedido *p)
{
    char cliente[TAM_NOME];
    int bairro, valor, data;
    do {
        if (!ler_linha("Cliente: ", cliente, sizeof cliente))
            return 0;
    } while (cliente[0] == '\0');
    if (!ler_bairro("Bairro (número): ", &bairro) || !ler_reais("Valor (R$): ", &valor) ||
        !ler_data("Data (AAAAMMDD): ", &data))
        return 0;
    pedido_preencher(p, p->id, cliente, bairro, valor, data);
    return 1;
}

/* Menu interativo */
static void menu(Delivery *d)
{
    for (;;) {
        printf("\n=== Delivery Caxias (%zu pedidos) ===\n", colecao_tamanho(d->pedidos));
        printf(" 1 Novo pedido          2 Buscar por id       3 Alterar pedido\n");
        printf(" 4 Cancelar pedido      5 Listar por valor    6 Faixa de valor\n");
        printf(" 7 Pedidos de um dia    8 Pedidos próximos    9 Rota entre bairros\n");
        printf(" 0 Sair\n");
        long opcao, id, a;
        int ia, ib;
        Pedido p;
        if (!ler_inteiro("> ", 0, 9, &opcao) || opcao == 0)
            return;
        switch (opcao) {
        case 1:
            if (!ler_inteiro("Id: ", 1, 999999, &id))
                return;
            pedido_preencher(&p, (int)id, "", 0, 0, 0);
            if (colecao_buscar(d->pedidos, &p.id)) {
                printf("Já existe pedido com esse id.\n");
                break;
            }
            if (!ler_campos(&p))
                return;
            printf("%s.\n", delivery_mensagem(colecao_inserir(d->pedidos, &p)));
            break;
        case 2:
        case 3:
        case 4: {
            if (!ler_inteiro("Id: ", 1, 999999, &id))
                return;
            int chave = (int)id;
            const Pedido *achado = colecao_buscar(d->pedidos, &chave);
            if (!achado) {
                printf("Pedido não encontrado.\n");
                break;
            }
            pedido_imprimir(achado);
            if (opcao == 3) {
                p = *achado;
                if (!ler_campos(&p))
                    return;
                printf("%s.\n", delivery_mensagem(colecao_atualizar(d->pedidos, &p)));
            } else if (opcao == 4) {
                printf("%s.\n", delivery_mensagem(colecao_remover(d->pedidos, &chave)));
            }
            break;
        }
        case 5:
            delivery_listar_por_valor(d);
            break;
        case 6:
            if (!ler_reais("De (R$): ", &ia) || !ler_reais("Até (R$): ", &ib))
                return;
            delivery_listar_faixa(d, ia, ib);
            break;
        case 7:
            if (!ler_data("Data (AAAAMMDD): ", &ia))
                return;
            delivery_pedidos_do_dia(d, ia);
            break;
        case 8:
            if (!ler_bairro("Bairro de partida: ", &ia) || !ler_inteiro("Até quantos bairros de distância: ", 0, TOTAL_BAIRROS, &a))
                return;
            delivery_pedidos_proximos(d, ia, (int)a);
            break;
        case 9:
            if (!ler_bairro("Origem: ", &ia) || !ler_bairro("Destino: ", &ib))
                return;
            delivery_rota(d, ia, ib);
            break;
        }
    }
}

static void titulo(int passo, const char *texto)
{
    printf("\n--- %d. %s ---\n", passo, texto);
}

/* Roteiro de demonstração */
static void demo(Delivery *d)
{
    titulo(1, "Carregar 12 pedidos (cada um entra na hash e na AVL)");
    printf("  %zu pedidos; hash com %zu posições; AVL com altura %d; consistente: %s\n",
           colecao_tamanho(d->pedidos), colecao_capacidade_hash(d->pedidos),
           colecao_altura_avl(d->pedidos), colecao_consistente(d->pedidos) ? "sim" : "NÃO");

    titulo(2, "Buscar o pedido 7 pelo id (hash, O(1) em média)");
    int chave = 7;
    const Pedido *p7 = colecao_buscar(d->pedidos, &chave);
    if (p7)
        pedido_imprimir(p7);

    titulo(3, "Tentar inserir outro pedido com id 7");
    Pedido novo;
    pedido_preencher(&novo, 7, "Repetido", 0, 1000, 20261128);
    printf("  resultado: %s\n", delivery_mensagem(colecao_inserir(d->pedidos, &novo)));

    titulo(4, "Listar por valor (percurso em ordem da AVL)");
    delivery_listar_por_valor(d);

    titulo(5, "Pedidos entre R$ 20,00 e R$ 40,00 (faixa na AVL)");
    delivery_listar_faixa(d, 2000, 4000);

    titulo(6, "Alterar o valor do pedido 4 de R$ 18,90 para R$ 80,00");
    chave = 4;
    Pedido alterado = *(const Pedido *)colecao_buscar(d->pedidos, &chave);
    alterado.valor = 8000;
    printf("  resultado: %s\n", delivery_mensagem(colecao_atualizar(d->pedidos, &alterado)));
    printf("  o pedido 4 saiu do começo e foi para o fim da ordem por valor:\n");
    delivery_listar_por_valor(d);

    titulo(7, "Cancelar o pedido 5 (sai da hash e da AVL)");
    chave = 5;
    printf("  resultado: %s\n", delivery_mensagem(colecao_remover(d->pedidos, &chave)));
    printf("  buscar 5 de novo: %s\n", colecao_buscar(d->pedidos, &chave) ? "achou" : "não existe mais");
    printf("  %zu pedidos; consistente: %s\n", colecao_tamanho(d->pedidos),
           colecao_consistente(d->pedidos) ? "sim" : "NÃO");

    titulo(8, "Pedidos do dia 28/11/2026");
    delivery_pedidos_do_dia(d, 20261128);

    titulo(9, "Pedidos a até 1 bairro do Centro");
    delivery_pedidos_proximos(d, 0, 1);

    titulo(10, "Rota da Trizidela até a Nova Caxias");
    delivery_rota(d, 2, 9);
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc > 1 && strcmp(argv[1], "--bench") == 0) {
        bench_rodar();
        return 0;
    }
    Delivery d;
    if (delivery_iniciar(&d) != 0 || delivery_carregar_exemplos(&d) != 0) {
        fprintf(stderr, "Sem memória para iniciar.\n");
        delivery_encerrar(&d);
        return 1;
    }
    if (argc > 1 && strcmp(argv[1], "--demo") == 0)
        demo(&d);
    else
        menu(&d);
    delivery_encerrar(&d);
    return 0;
}

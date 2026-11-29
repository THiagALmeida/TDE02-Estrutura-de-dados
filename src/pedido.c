#include <stdio.h>
#include <string.h>

#include "bairros.h"
#include "pedido.h"

const void *pedido_chave(const void *registro)
{
    return &((const Pedido *)registro)->id;
}

/* Comparação sem overflow */
static int comparar_int(int x, int y)
{
    return (x > y) - (x < y);
}

int pedido_cmp_id(const void *a, const void *b)
{
    return comparar_int(((const Pedido *)a)->id, ((const Pedido *)b)->id);
}

/* Ordem por valor, desempate pelo id */
int pedido_cmp_valor(const void *a, const void *b)
{
    const Pedido *x = a, *y = b;
    int c = comparar_int(x->valor, y->valor);
    return c ? c : comparar_int(x->id, y->id);
}

int pedido_cmp_data(const void *a, const void *b)
{
    const Pedido *x = a, *y = b;
    int c = comparar_int(x->data, y->data);
    return c ? c : comparar_int(x->id, y->id);
}

int pedido_cmp_so_data(const void *a, const void *b)
{
    return comparar_int(((const Pedido *)a)->data, ((const Pedido *)b)->data);
}

/* Data AAAAMMDD */
int pedido_data_valida(int data)
{
    int ano = data / 10000, mes = data / 100 % 100, dia = data % 100;
    static const int dias[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (ano < 2000 || ano > 2100 || mes < 1 || mes > 12 || dia < 1)
        return 0;
    int bissexto = (ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0;
    int maximo = dias[mes - 1] + (mes == 2 && bissexto);
    return dia <= maximo;
}

/* Zera o struct: a chave é comparada byte a byte */
void pedido_preencher(Pedido *p, int id, const char *cliente, int bairro, int valor, int data)
{
    memset(p, 0, sizeof *p);
    p->id = id;
    snprintf(p->cliente, sizeof p->cliente, "%s", cliente ? cliente : "");
    p->bairro = bairro;
    p->valor = valor;
    p->data = data;
}

/* Alinhamento contando letras UTF-8 */
static void imprimir_coluna(const char *texto, int largura)
{
    int letras = 0;
    for (const unsigned char *c = (const unsigned char *)texto; *c; c++)
        letras += (*c & 0xC0) != 0x80;
    printf("%s%*s", texto, largura > letras ? largura - letras : 0, "");
}

void pedido_imprimir(const Pedido *p)
{
    printf("  #%-4d ", p->id);
    imprimir_coluna(p->cliente, 17);
    imprimir_coluna(bairro_nome(p->bairro), 16);
    printf("R$ %4d,%02d  %02d/%02d/%04d\n", p->valor / 100, p->valor % 100,
           p->data % 100, p->data / 100 % 100, p->data / 10000);
}

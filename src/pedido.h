/* Registro Pedido e comparadores */
#ifndef PEDIDO_H
#define PEDIDO_H

#include <stddef.h>

#define TAM_NOME 40

typedef struct {
    int id;
    char cliente[TAM_NOME];
    int bairro; /* índice no grafo */
    int valor; /* centavos */
    int data; /* AAAAMMDD */
} Pedido;

const void *pedido_chave(const void *registro);

int pedido_cmp_id(const void *a, const void *b);
int pedido_cmp_valor(const void *a, const void *b);
int pedido_cmp_data(const void *a, const void *b);
int pedido_cmp_so_data(const void *a, const void *b);

int pedido_data_valida(int data);
void pedido_preencher(Pedido *p, int id, const char *cliente, int bairro, int valor, int data);
void pedido_imprimir(const Pedido *p);

#endif

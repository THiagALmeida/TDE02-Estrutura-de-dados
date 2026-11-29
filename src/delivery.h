/* Consultas do delivery sobre o framework */
#ifndef DELIVERY_H
#define DELIVERY_H

#include "colecao.h"
#include "grafo.h"

typedef struct {
    Colecao *pedidos;
    Grafo *mapa;
} Delivery;

int delivery_iniciar(Delivery *d);
void delivery_encerrar(Delivery *d);
int delivery_carregar_exemplos(Delivery *d);

void delivery_listar_por_valor(const Delivery *d);
void delivery_listar_faixa(const Delivery *d, int valor_min, int valor_max);
void delivery_pedidos_do_dia(const Delivery *d, int data);
void delivery_pedidos_proximos(const Delivery *d, int bairro, int max_saltos);
void delivery_rota(const Delivery *d, int origem, int destino);

const char *delivery_mensagem(ResultadoColecao r);

#endif

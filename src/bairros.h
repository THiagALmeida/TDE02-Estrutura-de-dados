/* Bairros de Caxias-MA e grafo de vizinhança */
#ifndef BAIRROS_H
#define BAIRROS_H

#include "grafo.h"

#define TOTAL_BAIRROS 10

const char *bairro_nome(int bairro);
Grafo *bairros_montar_grafo(void);
void bairros_listar(void);

#endif

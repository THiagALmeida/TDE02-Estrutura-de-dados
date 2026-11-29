#include <stdio.h>

#include "bairros.h"

static const char *const NOMES[TOTAL_BAIRROS] = {
    "Centro", "Ponte", "Trizidela", "Pirajá", "Cangalheiro",
    "Seriema", "Volta Redonda", "Castelo Branco", "Teso Duro", "Nova Caxias",
};

/* Ligações simplificadas (não é mapa oficial) */
static const int LIGACOES[][2] = {
    { 0, 1 }, { 1, 2 }, { 0, 3 }, { 0, 4 }, { 4, 5 }, { 5, 6 },
    { 3, 6 }, { 0, 7 }, { 7, 8 }, { 8, 9 }, { 6, 9 },
};

const char *bairro_nome(int bairro)
{
    return bairro >= 0 && bairro < TOTAL_BAIRROS ? NOMES[bairro] : "?";
}

Grafo *bairros_montar_grafo(void)
{
    Grafo *g = grafo_criar(TOTAL_BAIRROS);
    if (!g)
        return NULL;
    for (size_t i = 0; i < sizeof LIGACOES / sizeof LIGACOES[0]; i++) {
        if (grafo_ligar(g, LIGACOES[i][0], LIGACOES[i][1]) < 0) {
            grafo_destruir(g);
            return NULL;
        }
    }
    return g;
}

void bairros_listar(void)
{
    for (int i = 0; i < TOTAL_BAIRROS; i++)
        printf("  %d - %s\n", i, NOMES[i]);
}

# Como funciona

Os números citados estão medidos em [RESULTADOS.md](RESULTADOS.md).

## 1. Visão geral

Cada registro é guardado uma vez e indexado em várias estruturas.

| Consulta | Estrutura | Custo |
|---|---|---|
| Por id | tabela hash | $O(1)$ médio |
| Ordenada por valor | AVL, percurso em ordem | $O(n)$ |
| Por faixa de valor | AVL, poda por faixa | $O(\log n + k)$ |
| Por outro critério (data) | vetor de ponteiros + merge sort | $O(n \log n)$ |
| Pedidos de um dia | busca binária | $O(\log n)$ |
| Proximidade e rota entre bairros | grafo + BFS | $O(V + E)$ |

## 2. Núcleo genérico

[src/generico.h](src/generico.h)

| Tipo de função | Papel |
|---|---|
| `FuncChave` | endereço da chave dentro do registro |
| `FuncComparar` | ordem entre dois registros; deve ser total (desempata pela chave) |
| `FuncVisitar` | ação aplicada a cada registro num percurso |

- **Independência do domínio:** os módulos do núcleo guardam `void*` e não incluem `pedido.h`, o mesmo modelo do `qsort`.
- **Reuso:** [testar_colecao_produtos](tests/testes.c#L258) usa a mesma coleção com outro struct, de chave texto, sem alterar o núcleo.

## 3. Tabela hash

[src/hash.c](src/hash.c)

| Item | Escolha | Motivo |
|---|---|---|
| Colisões | encadeamento separado | a remoção não exige marcador de "apagado" |
| Função | FNV-1a 64 bits ([fnv1a](src/hash.c#L25)) | a djb2 colide em chaves binárias ([RESULTADOS §3](RESULTADOS.md#3-djb2-x-fnv-1a)) |
| Índice | $h \mathbin{\&} (m - 1)$ ([indice](src/hash.c#L37)) | capacidade potência de 2 |
| Rehash | dobra quando $\alpha > 3/4$ ([crescer](src/hash.c#L82)) | custo amortizado $O(1)$ por inserção |

Com $n$ registros em $m$ posições, a carga é $\alpha = n/m$ e as comparações esperadas são:

$$
C_{\text{sem sucesso}} = \alpha \qquad\qquad C_{\text{com sucesso}} = 1 + \frac{\alpha}{2}
$$

## 4. Árvore AVL

[src/avl.c](src/avl.c)

A altura fica guardada em cada nó, e todo nó mantém o fator de balanço

$$
b = h_{\text{esq}} - h_{\text{dir}} \in \{-1,\ 0,\ 1\}
$$

o que limita a altura da árvore a

$$
h < 1{,}44 \cdot \log_2(n + 2)
$$

| Caso | Correção ([balancear](src/avl.c#L54)) |
|---|---|
| esquerda-esquerda | rotação à direita |
| direita-direita | rotação à esquerda |
| esquerda-direita | esquerda no filho, depois direita |
| direita-esquerda | direita no filho, depois esquerda |

- **Remoção com dois filhos:** substitui pelo sucessor in-order ([remover](src/avl.c#L165)).
- **Faixa:** poda as subárvores fora de [min, max] ([faixa](src/avl.c#L215)).
- **Validação:** confere ordem, alturas e balanço de todos os nós ([validar](src/avl.c#L246)).

## 5. Coleção (CRUD)

[src/colecao.c](src/colecao.c)

| Operação | Sequência | Garantia |
|---|---|---|
| inserir ([L48](src/colecao.c#L48)) | copia → hash → AVL | se a AVL falha, desfaz a hash |
| alterar ([L79](src/colecao.c#L79)) | backup → sai da AVL com o valor antigo → copia o novo → volta à AVL | restaura o backup em caso de falha |
| excluir ([L106](src/colecao.c#L106)) | AVL → hash → `free` | nenhum ponteiro solto |
| vetor ([L144](src/colecao.c#L144)) | ponteiros da AVL + merge sort | ordena por outro critério sem outra árvore |

- **Memória:** a coleção guarda uma cópia do registro e é a única que a libera.
- **Invariante:** mesmo tamanho na hash e na AVL, e todo registro da AVL achado na hash pelo mesmo ponteiro ([colecao_consistente](src/colecao.c#L185)).

## 6. Ordenação

[src/ordenacao.c](src/ordenacao.c)

| Algoritmo | Melhor | Médio | Pior | Estável | Memória extra |
|---|---|---|---|---|---|
| merge sort ([L38](src/ordenacao.c#L38)) | $n \log n$ | $n \log n$ | $n \log n$ | sim | $O(n)$ |
| insertion sort ([L51](src/ordenacao.c#L51)) | $n$ | $n^2/4$ | $n^2/2$ | sim | $O(1)$ |

- **O que é ordenado:** ponteiros, e não registros.
- **Estabilidade:** no empate, a intercalação pega o elemento da esquerda.
- **Fora do escopo:** quick sort e heap sort.

## 7. Busca

[src/busca.c](src/busca.c)

| Algoritmo | Requisito | Comparações |
|---|---|---|
| binária ([L4](src/busca.c#L4)) | vetor ordenado | $\le \lceil \log_2 n \rceil$ |
| linear ([L23](src/busca.c#L23)) | nenhum | $n$ (ausente), $n/2$ em média (presente) |

- **Intervalo:** semiaberto [início, fim), sem underflow de `size_t`.
- **Meio:** $\text{meio} = \text{início} + \lfloor (\text{fim} - \text{início}) / 2 \rfloor$, sem overflow.
- **Pedidos de um dia:** a busca acha um pedido do dia e expande para os dois lados ([delivery_pedidos_do_dia](src/delivery.c#L86)).

## 8. Grafo

[src/grafo.c](src/grafo.c), [src/bairros.c](src/bairros.c)

- **Modelo:** 10 bairros de Caxias-MA e 11 ligações, grafo não direcionado e sem peso. As ligações são simplificadas, não um mapa oficial.

| Representação | Memória | BFS |
|---|---|---|
| lista de adjacência (usada) | $O(V + E)$ | $O(V + E)$ |
| matriz de adjacência | $O(V^2)$ | $O(V^2)$ |

- **BFS** ([grafo_bfs](src/grafo.c#L85)): dá o menor número de arestas e o vetor `pai`.
- **Usos:** [delivery_pedidos_proximos](src/delivery.c#L133) e [delivery_rota](src/delivery.c#L149).
- **Distância em km:** exigiria pesos nas arestas e Dijkstra.

## 9. Domínio

[src/pedido.c](src/pedido.c), [src/delivery.c](src/delivery.c), [src/main.c](src/main.c)

| Decisão | Motivo |
|---|---|
| valor em centavos (`int`) | sem erro de arredondamento do `float` |
| data `AAAAMMDD` (`int`) | a ordem numérica é a ordem cronológica |
| `(x > y) - (x < y)` | evita overflow de `x - y` |
| struct zerado antes de preencher | a chave é comparada byte a byte |
| `fgets` + `strtol` | entrada inválida não trava o menu |

## 10. Testes

[tests/testes.c](tests/testes.c): 14.667 verificações, compiladas com AddressSanitizer.

| Módulo | Cobertura |
|---|---|
| hash | 5.000 inserções a partir de 8 posições, carga $\le 3/4$, repetidos, remoção |
| AVL | 4.096 inserções crescentes, altura $\le 18$, remoções aleatórias com validação |
| coleção | cópia independente, alteração com mudança de ordem, exclusão sincronizada, faixa x contagem linear |
| reuso | coleção com `Produto` de chave texto |
| ordenação | merge = insertion, estabilidade, 2.000 valores com repetição |
| busca | presente, ausente, vazio, $\le \lceil \log_2 n \rceil$ comparações |
| grafo | distâncias, caminho, vértice isolado, arestas inválidas |
| datas | bissexto, dia e mês inválidos |

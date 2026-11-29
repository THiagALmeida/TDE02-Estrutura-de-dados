# Delivery Caxias 2: framework de coleções em C

TDE 02 de Estrutura de Dados, UniFacema, ADS, 2º período.

Uma lanchonete com entrega em Caxias-MA precisa achar um pedido pelo número, listar pedidos por valor, ver os pedidos de um dia e saber quais entregas estão perto umas das outras. Este projeto é um **framework reutilizável de CRUD em C** que guarda os pedidos uma vez só e indexa o mesmo registro em várias estruturas, cada uma escolhida pela pergunta que responde melhor.

## Documentos

| Documento | Conteúdo |
|---|---|
| [COMO_FUNCIONA.md](COMO_FUNCIONA.md) | cada estrutura: o que faz, por que foi escolhida, a linha do código e o que explicar |
| [RESULTADOS.md](RESULTADOS.md) | benchmark, leitura dos números, a troca da função hash e as limitações |

## Como compilar e rodar

Windows, com o Visual Studio Build Tools:

```bat
build.bat                  :: compila bin\delivery.exe e bin\testes.exe
bin\testes.exe             :: testes automáticos
bin\delivery.exe --demo    :: roteiro pronto passando por todas as estruturas
bin\delivery.exe           :: menu interativo, já com 12 pedidos de exemplo
bin\delivery.exe --bench   :: benchmark de busca e ordenação (cerca de 7 s)
build.bat asan             :: compila com AddressSanitizer (detecta erro de memória)
```

Linux, macOS ou MinGW: `make`, `make testes` ou `make asan`.

## Qual estrutura responde cada pergunta

| Pergunta | Estrutura | Arquivo | Custo |
|---|---|---|---|
| Qual é o pedido 42? | tabela hash com encadeamento (FNV-1a, rehash com carga 3/4) | [src/hash.c](src/hash.c) | O(1) em média |
| Listar por valor; pedidos entre R$ 20 e R$ 40 | árvore AVL | [src/avl.c](src/avl.c) | O(log n); faixa O(log n + k) |
| Ordenar por data | vetor de ponteiros + merge sort | [src/ordenacao.c](src/ordenacao.c) | O(n log n) |
| Pedidos do dia 28/11 | busca binária | [src/busca.c](src/busca.c) | O(log n) |
| Pedidos perto do Centro; rota entre bairros | grafo em lista de adjacência + BFS | [src/grafo.c](src/grafo.c) | O(V + E) |
| Inserir, alterar e excluir em todas de uma vez | coleção (o núcleo do framework) | [src/colecao.c](src/colecao.c) | soma das anteriores |

## Organização do código

```
src/generico.h     tipos de função (chave, comparação, visita), como no qsort  \
src/hash.c         tabela hash                                                  |  núcleo genérico:
src/avl.c          árvore AVL                                                   |  só void* e ponteiros
src/ordenacao.c    merge sort e insertion sort                                  |  de função, não conhece
src/busca.c        busca binária e linear                                       |  o Pedido
src/grafo.c        grafo e BFS                                                  |
src/colecao.c      CRUD sincronizado entre hash e AVL                          /
src/pedido.c       o registro Pedido e seus comparadores                       \
src/bairros.c      bairros de Caxias e as ligações                              |  domínio:
src/delivery.c     consultas do delivery sobre o framework                      |  Delivery Caxias
src/main.c         menu, --demo e --bench                                       |
src/bench.c        benchmark                                                   /
tests/testes.c     14.667 verificações automáticas
```

## Resultado principal

Busca por id com **1 milhão de pedidos**, média de comparações e tempo por busca:

| Estrutura | Comparações | Tempo |
|---|---:|---:|
| hash | 0,76 | 0,2 µs |
| AVL | 19,15 | 1,2 µs |
| busca binária | 18,97 | 1,1 µs |
| busca linear | 743.509 | 2.774 µs |

A hash é cerca de 14 mil vezes mais rápida que a busca linear. A AVL e a binária fazem perto de log2 n comparações. Ordenando 50 mil pedidos, o merge sort fez 718 mil comparações contra 624 milhões do insertion sort.

A medição também mudou uma decisão de projeto: a função hash djb2 colidia com ids inteiros e foi trocada pela FNV-1a, o que derrubou a busca de 2,49 para 0,67 comparações. Os detalhes estão em [RESULTADOS.md](RESULTADOS.md).

## Como o trabalho atende cada critério

| Critério (peso) | Onde está |
|---|---|
| Relevância (3) | problema real de uma lanchonete de Caxias; todas as estruturas pedidas (ordenação, busca binária, BST/AVL, hash, árvores e grafos) num único framework de CRUD; reuso provado com um segundo tipo de registro nos testes |
| Análise Crítica (2) | [RESULTADOS.md](RESULTADOS.md): benchmark com semente fixa comparado com a teoria, a troca da djb2 pela FNV-1a decidida por medição, a tabela de qual estrutura usar em cada caso e as limitações |
| Organização (2) | um arquivo por estrutura, núcleo separado do domínio, este README e os dois documentos de apoio |
| Adequação (2) | C11, a linguagem da disciplina; código comentado por seção; compila sem avisos e passa nos testes com AddressSanitizer |
| ABNT (1) | relatório em ABNT com as referências abaixo |

## Referências

CORMEN, T. H. et al. **Algoritmos: teoria e prática**. 3. ed. Rio de Janeiro: Elsevier, 2012.

KNUTH, D. E. **The Art of Computer Programming, v. 3: Sorting and Searching**. 2. ed. Reading: Addison-Wesley, 1998.

ADELSON-VELSKY, G. M.; LANDIS, E. M. An algorithm for the organization of information. **Soviet Mathematics Doklady**, v. 3, p. 1259-1263, 1962.

FOWLER, G.; NOLL, L. C.; VO, K.-P. **FNV Hash**. Disponível em: http://www.isthe.com/chongo/tech/comp/fnv/.

Slides da disciplina Estrutura de Dados, UniFacema, 2026.

## Contribuições

| Membro | Parte |
|---|---|
| | [src/colecao.c](src/colecao.c): CRUD sincronizado e regra de memória |
| | [src/hash.c](src/hash.c): encadeamento, FNV-1a, rehash |
| | [src/avl.c](src/avl.c): rotações, remoção, faixa |
| | [src/ordenacao.c](src/ordenacao.c), [src/busca.c](src/busca.c), [src/bench.c](src/bench.c) |
| | [src/grafo.c](src/grafo.c), [src/bairros.c](src/bairros.c), relatório ABNT |

Uso de IA: o código foi desenvolvido com apoio de assistente de IA. O grupo revisou, testou e mediu cada parte.

# Resultados

Reproduzir com `build.bat` e depois `bin\delivery.exe --bench`. Código em [src/bench.c](src/bench.c).

## 1. Método

| Item | Valor |
|---|---|
| Ambiente | Windows 11, MSVC `/O2`, 29/11/2026 |
| Gerador | LCG 64 bits, sementes 42, 7 e 99 |
| Ids | 1..n embaralhados (Fisher-Yates) |
| Consultas de busca | 20.000 por n; a linear faz 2.000 (n ≤ 10⁴) ou 100 (n > 10⁴) |
| Consultas ausentes | 50% |
| Medidas | comparações (reprodutíveis) e tempo (dependem da máquina) |

## 2. Busca por id

Comparações médias por consulta:

| n | hash | AVL | binária | linear |
|---:|---:|---:|---:|---:|
| 10³ | 0,81 | 9,63 | 9,00 | 753,9 |
| 10⁴ | 0,84 | 13,28 | 12,68 | 7.518,9 |
| 10⁵ | 0,67 | 16,47 | 15,85 | 73.895,8 |
| 10⁶ | 0,76 | 19,15 | 18,97 | 743.509,0 |

Tempo médio por consulta (µs):

| n | hash | AVL | binária | linear |
|---:|---:|---:|---:|---:|
| 10³ | 0,012 | 0,050 | 0,032 | 0,92 |
| 10⁴ | 0,024 | 0,086 | 0,069 | 10,58 |
| 10⁵ | 0,092 | 0,593 | 0,439 | 120,20 |
| 10⁶ | 0,203 | 1,215 | 1,118 | 2.774,26 |

Forma das estruturas:

| n | altura AVL | ⌈log2 n⌉ | razão | carga α |
|---:|---:|---:|---:|---:|
| 10³ | 12 | 10 | 1,20 | 0,49 |
| 10⁴ | 16 | 14 | 1,14 | 0,61 |
| 10⁵ | 20 | 17 | 1,18 | 0,38 |
| 10⁶ | 24 | 20 | 1,20 | 0,48 |

Teoria x medido:

| Estrutura | Modelo | Previsto (n = 10⁶) | Medido |
|---|---|---:|---:|
| hash | [α + (1 + α/2)] / 2, α = 0,48 | 0,86 | 0,76 |
| AVL | altura ≤ 1,44·log2 n | ≤ 28,7 | 24 |
| binária | ≤ ⌈log2 n⌉ | ≤ 20 | 18,97 |
| linear | (0,5n + n) / 2 = 0,75n | 750.000 | 743.509 |

- **Hash:** as comparações não dependem de n. O tempo sobe de 0,012 para 0,203 µs por falta de cache.
- **AVL x binária:** fazem o mesmo número de comparações. A binária é mais rápida porque o vetor é contíguo na memória.
- **Hash x linear (n = 10⁶):** 2.774,26 / 0,203 ≈ 13.700 vezes.

## 3. djb2 x FNV-1a

Comparações médias por consulta na hash:

| n | α | previsto | djb2 | FNV-1a |
|---:|---:|---:|---:|---:|
| 10³ | 0,49 | 0,87 | 1,17 | 0,81 |
| 10⁴ | 0,61 | 0,96 | 1,15 | 0,84 |
| 10⁵ | 0,38 | 0,79 | 2,49 | 0,67 |
| 10⁶ | 0,48 | 0,86 | 2,19 | 0,76 |

**Causa.** Para uma chave de 4 bytes:

h = 5381·33⁴ + b0·33³ + b1·33² + b2·33 + b3

Como 33 < 256, os pares (b0, b1) e (b0 − 1, b1 + 33) produzem o mesmo h, porque −33³ + 33·33² = 0. É uma colisão na própria função, independente do tamanho da tabela.

**Hipótese descartada.** O corte pelos bits altos (hashing de Fibonacci) manteve exatamente 2,49 comparações.

**Correção.** FNV-1a 64 bits: h ← (h ⊕ byte) · 1099511628211.

## 4. Ordenação

Ordenação de pedidos por valor:

| n | comp. merge | ms merge | comp. insertion | ms insertion | resultado igual |
|---:|---:|---:|---:|---:|:---:|
| 10³ | 8.697 | 0,07 | 257.067 | 1,67 | sim |
| 10⁴ | 120.412 | 1,50 | 25.365.528 | 57,17 | sim |
| 5·10⁴ | 718.113 | 10,52 | 624.619.776 | 1.584,78 | sim |
| 10⁶ | 18.673.488 | 256,50 | — | — | — |

Teoria x medido (n = 5·10⁴):

| Algoritmo | Modelo | Previsto | Medido |
|---|---|---:|---:|
| merge | n·log2 n | 780.482 | 718.113 |
| insertion | n²/4 | 625.000.000 | 624.619.776 |

- **Crescimento de 10³ para 10⁴:** insertion ×98,7 (~n²) e merge ×13,8 (~n log n).
- **Diferença em n = 5·10⁴:** merge 150 vezes mais rápido.
- **Insertion com n = 10⁶:** não rodado. A estimativa é (10⁶ / 5·10⁴)² × 1,58 s = 400 × 1,58 s ≈ 10 min.

## 5. Qualidade

| Verificação | Resultado |
|---|---|
| MSVC `/W4 /WX` | 0 avisos |
| `testes.exe` com AddressSanitizer | 14.667 verificações, 0 falhas |
| `--demo` com AddressSanitizer | sem erros de memória |
| CRUD pelo menu (entrada com CRLF e BOM) | aprovado |

## 6. Escolha por caso de uso

| Caso | Estrutura |
|---|---|
| acesso por chave | hash |
| ordem, faixa, mínimo e máximo, com muitas alterações | AVL |
| ordem com dados estáveis | vetor ordenado + binária |
| ordenação eventual por outro critério | merge sort sobre ponteiros |
| relações entre registros | grafo + BFS |

## 7. Limitações

- **Persistência:** os dados ficam só em memória.
- **Grafo:** simplificado e sem peso. A distância em km exigiria Dijkstra.
- **Pedidos próximos:** a consulta é O(n), porque não há índice por bairro.
- **Chave:** é comparada por `memcmp`, então tem tamanho fixo e o struct precisa ser zerado.
- **Ordenação:** quick sort e heap sort não foram implementados.
- **Hash:** não usa semente aleatória, então é vulnerável a colisões provocadas.
- **Tempos:** foram medidos em uma única máquina.

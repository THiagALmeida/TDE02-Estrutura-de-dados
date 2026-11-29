# Resultados

Reproduzir com `build.bat` e depois `bin\delivery.exe --bench`. Código em [src/bench.c](src/bench.c).

## 1. Método

| Item | Valor |
|---|---|
| Ambiente | Windows 11, MSVC `/O2`, 29/11/2026 |
| Gerador | LCG de 64 bits, sementes 42, 7 e 99 |
| Ids | $1, \dots, n$ embaralhados (Fisher-Yates) |
| Consultas de busca | 20.000 por $n$; a linear faz 2.000 ($n \le 10^4$) ou 100 ($n > 10^4$) |
| Consultas por id ausente | 50% |
| Medidas | comparações (reprodutíveis) e tempo (depende da máquina) |

## 2. Busca por id

Comparações médias por consulta:

| $n$ | hash | AVL | binária | linear |
|---:|---:|---:|---:|---:|
| $10^3$ | 0,81 | 9,63 | 9,00 | 753,9 |
| $10^4$ | 0,84 | 13,28 | 12,68 | 7.518,9 |
| $10^5$ | 0,67 | 16,47 | 15,85 | 73.895,8 |
| $10^6$ | 0,76 | 19,15 | 18,97 | 743.509,0 |

Tempo médio por consulta (µs):

| $n$ | hash | AVL | binária | linear |
|---:|---:|---:|---:|---:|
| $10^3$ | 0,012 | 0,050 | 0,032 | 0,92 |
| $10^4$ | 0,024 | 0,086 | 0,069 | 10,58 |
| $10^5$ | 0,092 | 0,593 | 0,439 | 120,20 |
| $10^6$ | 0,203 | 1,215 | 1,118 | 2.774,26 |

Forma das estruturas:

| $n$ | altura da AVL $h$ | $\lceil \log_2 n \rceil$ | $h / \lceil \log_2 n \rceil$ | carga $\alpha$ |
|---:|---:|---:|---:|---:|
| $10^3$ | 12 | 10 | 1,20 | 0,49 |
| $10^4$ | 16 | 14 | 1,14 | 0,61 |
| $10^5$ | 20 | 17 | 1,18 | 0,38 |
| $10^6$ | 24 | 20 | 1,20 | 0,48 |

### Teoria x medido ($n = 10^6$)

**Hash.** Metade das consultas acha o registro e metade não. Com $\alpha = 0{,}48$:

$$
\bar{C} = \frac{1}{2}\left[\alpha + \left(1 + \frac{\alpha}{2}\right)\right] = \frac{1}{2}\,(0{,}48 + 1{,}24) = 0{,}86
$$

**AVL.** A altura nunca passa de

$$
h < 1{,}44 \cdot \log_2(n + 2) = 1{,}44 \times 19{,}93 \approx 28{,}7
$$

**Busca binária.** No máximo

$$
\lceil \log_2 10^6 \rceil = 20 \text{ comparações}
$$

**Busca linear.** Quem existe é achado, em média, na metade do vetor; quem não existe exige percorrer tudo:

$$
\bar{C} = \frac{1}{2}\left(\frac{n}{2} + n\right) = 0{,}75\,n = 750.000
$$

| Estrutura | Previsto | Medido |
|---|---:|---:|
| hash | 0,86 | 0,76 |
| AVL (altura) | $< 28{,}7$ | 24 |
| binária | $\le 20$ | 18,97 |
| linear | 750.000 | 743.509 |

- **Hash:** as comparações não dependem de $n$. O tempo sobe de 0,012 para 0,203 µs por falta de cache.
- **AVL x binária:** fazem o mesmo número de comparações. A binária é mais rápida porque o vetor é contíguo na memória.
- **Hash x linear em $n = 10^6$:**

$$
\frac{2.774{,}26\ \mu s}{0{,}203\ \mu s} \approx 13.700 \text{ vezes}
$$

## 3. djb2 x FNV-1a

Comparações médias por consulta na hash:

| $n$ | $\alpha$ | previsto | djb2 | FNV-1a |
|---:|---:|---:|---:|---:|
| $10^3$ | 0,49 | 0,87 | 1,17 | 0,81 |
| $10^4$ | 0,61 | 0,96 | 1,15 | 0,84 |
| $10^5$ | 0,38 | 0,79 | 2,49 | 0,67 |
| $10^6$ | 0,48 | 0,86 | 2,19 | 0,76 |

**Causa.** Para uma chave de 4 bytes $(b_0, b_1, b_2, b_3)$, a djb2 calcula

$$
h = 5381 \cdot 33^4 + b_0 \cdot 33^3 + b_1 \cdot 33^2 + b_2 \cdot 33 + b_3
$$

Trocando $b_0 \to b_0 - 1$ e $b_1 \to b_1 + 33$:

$$
\Delta h = -33^3 + 33 \cdot 33^2 = 0
$$

Os pares $(b_0, b_1)$ e $(b_0 - 1,\ b_1 + 33)$ dão o mesmo $h$, porque $33 < 256$. É colisão na própria função, independente do tamanho da tabela.

**Hipótese descartada.** O corte pelos bits altos (hashing de Fibonacci) manteve exatamente 2,49 comparações.

**Correção.** FNV-1a de 64 bits, aplicada a cada byte:

$$
h \leftarrow (h \oplus b_i) \cdot 1099511628211
$$

## 4. Ordenação

Ordenação de pedidos por valor:

| $n$ | comparações merge | ms merge | comparações insertion | ms insertion | resultado igual |
|---:|---:|---:|---:|---:|:---:|
| $10^3$ | 8.697 | 0,07 | 257.067 | 1,67 | sim |
| $10^4$ | 120.412 | 1,50 | 25.365.528 | 57,17 | sim |
| $5 \cdot 10^4$ | 718.113 | 10,52 | 624.619.776 | 1.584,78 | sim |
| $10^6$ | 18.673.488 | 256,50 | — | — | — |

### Teoria x medido ($n = 5 \cdot 10^4$)

$$
\text{merge: } n \log_2 n = 50.000 \times 15{,}61 \approx 780.482
$$

$$
\text{insertion: } \frac{n^2}{4} = \frac{(5 \cdot 10^4)^2}{4} = 625.000.000
$$

| Algoritmo | Previsto | Medido |
|---|---:|---:|
| merge | 780.482 | 718.113 |
| insertion | 625.000.000 | 624.619.776 |

**Crescimento de $10^3$ para $10^4$:**

$$
\text{insertion: } \frac{25.365.528}{257.067} \approx 98{,}7 \approx 10^2
\qquad
\text{merge: } \frac{120.412}{8.697} \approx 13{,}8
$$

**Diferença em $n = 5 \cdot 10^4$:**

$$
\frac{1.584{,}78\ \text{ms}}{10{,}52\ \text{ms}} \approx 150 \text{ vezes}
$$

**Insertion em $n = 10^6$** (não rodado):

$$
\left(\frac{10^6}{5 \cdot 10^4}\right)^2 \times 1{,}58\ \text{s} = 400 \times 1{,}58\ \text{s} \approx 10\ \text{min}
$$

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
| Acesso por chave | hash |
| Ordem, faixa, mínimo e máximo, com muitas alterações | AVL |
| Ordem com dados estáveis | vetor ordenado + busca binária |
| Ordenação eventual por outro critério | merge sort sobre ponteiros |
| Relações entre registros | grafo + BFS |

## 7. Limitações

- **Persistência:** os dados ficam só em memória.
- **Grafo:** simplificado e sem peso. A distância em km exigiria Dijkstra.
- **Pedidos próximos:** a consulta é $O(n)$, porque não há índice por bairro.
- **Chave:** é comparada por `memcmp`, então tem tamanho fixo e o struct precisa ser zerado.
- **Ordenação:** quick sort e heap sort não foram implementados.
- **Hash:** não usa semente aleatória, então é vulnerável a colisões provocadas.
- **Tempos:** foram medidos em uma única máquina.

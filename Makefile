# Compila com gcc ou clang (Linux, macOS, MinGW). make / make testes / make asan
CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
SRC = src/hash.c src/avl.c src/ordenacao.c src/busca.c src/grafo.c src/colecao.c src/pedido.c src/bairros.c

all: bin/delivery bin/testes

bin/delivery: $(SRC) src/delivery.c src/bench.c src/main.c src/*.h
	mkdir -p bin && $(CC) $(CFLAGS) $(SRC) src/delivery.c src/bench.c src/main.c -o $@

bin/testes: $(SRC) tests/testes.c src/*.h
	mkdir -p bin && $(CC) $(CFLAGS) $(SRC) tests/testes.c -o $@

testes: bin/testes
	./bin/testes

asan: CFLAGS = -std=c11 -Wall -Wextra -g -fsanitize=address,undefined
asan: clean all
	./bin/testes && ./bin/delivery --demo > /dev/null

clean:
	rm -rf bin

.PHONY: all testes asan clean

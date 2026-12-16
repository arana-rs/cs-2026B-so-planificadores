CFLAGS = -Wall -Wextra -Iinclude

OBJ = src/main.o src/extractor.o src/reporte.o src/visualizador.o src/rr.o src/fcfs.o src/sjf.o src/cfs.o
BIN = planificador

all: $(BIN)

$(BIN): $(OBJ)
	gcc $(CFLAGS) -o $(BIN) $(OBJ)

src/%.o: src/%.c
	gcc $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(BIN)

# Makefile para Proyecto HackRF

CC = gcc
CFLAGS = -O3 -march=native -Wall
LIBS_LIVE = -lhackrf -lm -lpthread
LIBS_OFFLINE = -lm

# Directorios
SRC_DIR = src
BIN_DIR = .

# Objetivos
all: detector offline

detector: $(SRC_DIR)/main.c $(SRC_DIR)/ringbuffer.h
	@echo "Compilando Detector en Vivo (HackRF)..."
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c -o $(BIN_DIR)/detector_live $(LIBS_LIVE)

offline: $(SRC_DIR)/offline.c $(SRC_DIR)/ringbuffer.h
	@echo "Compilando Probador Offline..."
	$(CC) $(CFLAGS) $(SRC_DIR)/offline.c -o $(BIN_DIR)/offline_test $(LIBS_OFFLINE)

clean:
	@echo "Limpiando..."
	rm -f detector_live offline_test
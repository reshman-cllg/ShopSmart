# ==============================================================================
# ShopSmart — E-Commerce Search & Sorting System
# Makefile for C CGI Backend and Test Suite
# ==============================================================================

CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -O2
LDFLAGS ?= -lm

SRC_DIR = backend
TEST_DIR = tests
BIN_DIR = cgi-bin
DATA_DIR = data/carts

BACKEND_SRCS = $(SRC_DIR)/products.c \
               $(SRC_DIR)/searching.c \
               $(SRC_DIR)/sorting.c \
               $(SRC_DIR)/avl.c \
               $(SRC_DIR)/heap.c \
               $(SRC_DIR)/trie.c \
               $(SRC_DIR)/hashing.c \
               $(SRC_DIR)/cart.c \
               $(SRC_DIR)/cgi.c

CGI_TARGET = $(BIN_DIR)/shop.cgi
TEST_TARGET = $(TEST_DIR)/test_suite

.PHONY: all clean test dirs

all: dirs $(CGI_TARGET) $(TEST_TARGET)

dirs:
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(DATA_DIR)
	@mkdir -p assets/images

$(CGI_TARGET): $(SRC_DIR)/main.c $(BACKEND_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built CGI Executable: $@"

$(TEST_TARGET): $(TEST_DIR)/test_suite.c $(BACKEND_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built Test Suite: $@"

test: $(TEST_TARGET)
	@echo "Running ShopSmart Automated Test Suite..."
	@./$(TEST_TARGET)

clean:
	rm -f $(BIN_DIR)/shop.cgi $(BIN_DIR)/shop.exe $(TEST_TARGET) $(TEST_TARGET).exe
	@echo "Cleaned build artifacts."

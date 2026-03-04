CC ?= gcc
CFLAGS ?= -Wall -Wextra -Werror -O2
CPPFLAGS += -Iinclude
LDFLAGS +=

BIN_DIR := bin
OBJ_DIR := build

SRC := src/bizdb.c src/hash_table.c src/customer_db.c
OBJ := $(SRC:%.c=$(OBJ_DIR)/%.o)

TEST_SRC := tests/test_db.c src/hash_table.c src/customer_db.c
TEST_OBJ := $(TEST_SRC:%.c=$(OBJ_DIR)/%.o)

.PHONY: all clean run test sanitize valgrind format

all: $(BIN_DIR)/bizdb

$(BIN_DIR)/bizdb: $(OBJ) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

$(BIN_DIR)/test_db: $(TEST_OBJ) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(TEST_OBJ) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: $(BIN_DIR)/bizdb
	$(BIN_DIR)/bizdb --db data/customers.tsv

test: $(BIN_DIR)/test_db
	$(BIN_DIR)/test_db

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) -g -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="$(LDFLAGS) -fsanitize=address,undefined" all test
	$(BIN_DIR)/test_db

valgrind: $(BIN_DIR)/test_db
	valgrind --leak-check=full --show-leak-kinds=all $(BIN_DIR)/test_db

clean:
	rm -rf $(BIN_DIR) $(OBJ_DIR) data/_test_out.tsv

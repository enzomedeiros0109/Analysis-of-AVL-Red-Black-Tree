CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -D_POSIX_C_SOURCE=200809L -I$(SRC_DIR) -MMD -MP

SRC_DIR = src
BIN_DIR = bin
OBJ_DIR = $(BIN_DIR)/obj
TARGET = $(BIN_DIR)/benchmark

TREE = $(firstword $(filter avl rbt,$(MAKECMDGOALS)))

SRC = $(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/benchmark/*.c) $(wildcard $(SRC_DIR)/avl/*/*.c) $(wildcard $(SRC_DIR)/red-black/*/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))
DEP = $(OBJ:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(TREE)

avl rbt:
	@:

clean:
	rm -f $(OBJ) $(DEP) $(TARGET)

fclean: clean
	rm -rf $(BIN_DIR)

re: fclean all

-include $(DEP)

.PHONY: all run avl rbt clean fclean re

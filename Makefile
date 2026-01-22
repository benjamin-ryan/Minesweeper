CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -L./lib -lSDL3
SRC = minesweeper.c
OBJ = minesweeper.o
EXEC = minesweeper 

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) -o $(EXEC) $(OBJ) $(LDFLAGS)

%.o: %c
	$(CC) -c $< -o $@ $(CFLAGS)

clean:
	rm -f $(OBJ) $(EXEC)

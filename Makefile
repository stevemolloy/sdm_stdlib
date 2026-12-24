CC        := clang
CFLAGS    := -Wall -Wextra -ggdb -O0
CINCLUDES := 

test: test.c
	$(CC) $(CFLAGS) $(CINCLUDES) -o test test.c

run: test
	./test

memcheck: test
	valgrind -s --leak-check=full ./test


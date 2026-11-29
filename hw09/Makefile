CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
CPPFLAGS = -I.

.PHONY: all test memcheck clean

# Default build target.
all: test_ht

# Compile the hash table implementation.
ht.o: ht.c ht.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c ht.c -o ht.o

# Compile the test program.
tests/test_ht.o: tests/test_ht.c ht.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c tests/test_ht.c -o tests/test_ht.o

# Link the object files into the test executable.
test_ht: ht.o tests/test_ht.o
	$(CC) $(CFLAGS) ht.o tests/test_ht.o -o test_ht

# Run all functional tests.
test: test_ht
	./test_ht

# Check for memory leaks and memory errors.
memcheck: test_ht
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 ./test_ht

# Remove generated compilation files.
clean:
	rm -f ht.o tests/test_ht.o test_ht

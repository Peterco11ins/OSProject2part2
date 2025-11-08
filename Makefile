CC=gcc
CFLAGS=-I. -pthread -std=c99
DEPS=BENSCHILLIBOWL.h
OBJS=BENSCHILLIBOWL.o main.o

%.o: %.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

bcb: $(OBJS)
	$(CC) -o $@ $(OBJS) $(CFLAGS)

.PHONY: clean
clean:
	rm -f bcb main *.o
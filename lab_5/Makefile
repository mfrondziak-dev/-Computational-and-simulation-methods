CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
LDLIBS ?= -lgsl -lgslcblas -lm

.PHONY: all run clean

all: integration

integration: integration.c
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

run: integration
	./integration

clean:
	rm -f integration

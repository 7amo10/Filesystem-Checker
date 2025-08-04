CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
TARGET = xcheck
SOURCES = xcheck.c
HEADERS = include/fs.h
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean test demo docs install uninstall

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

test: $(TARGET)
	@echo "Running basic tests..."
	@./tests/test.sh

demo: $(TARGET)
	@echo "Running comprehensive demo..."
	@./tests/demo.sh

quick-test: $(TARGET)
	@echo "Running quick test suite..."
	@./tests/quick_test.sh

docs:
	@echo "Documentation available in docs/ directory:"
	@ls -la docs/

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

uninstall:
	rm -f /usr/local/bin/$(TARGET)

help:
	@echo "Available targets:"
	@echo "  all        - Build the filesystem checker"
	@echo "  clean      - Remove build artifacts"
	@echo "  test       - Run basic tests"
	@echo "  demo       - Run comprehensive demo"
	@echo "  quick-test - Run quick test suite"
	@echo "  docs       - Show documentation files"
	@echo "  install    - Install to /usr/local/bin"
	@echo "  uninstall  - Remove from /usr/local/bin"
	@echo "  help       - Show this help message" 
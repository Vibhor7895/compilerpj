# Makefile for C Lexical Analyser Backend
# Build system for the lexer server

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -O2
LDFLAGS = -lmicrohttpd -lm

# Source files
SRCS = server.c lexer.c cJSON.c
OBJS = $(SRCS:.c=.o)

# Target executable
TARGET = lexer_server

# Test program
TEST_TARGET = test_lexer
TEST_SRCS = test_lexer.c lexer.c cJSON.c
TEST_OBJS = $(TEST_SRCS:.c=.o)

# Default target
all: $(TARGET)

# Build the server
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $(TARGET)"
	@echo "Run with: ./$(TARGET)"

# Build test program
test: $(TEST_TARGET)
	@echo "Running tests..."
	./$(TEST_TARGET)

$(TEST_TARGET): test_lexer.o lexer.o cJSON.o
	$(CC) $(CFLAGS) -o $@ $^ -lm
	@echo "Test build complete: $(TEST_TARGET)"

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Run the server
run: $(TARGET)
	./$(TARGET)

# Clean build artifacts
clean:
	rm -f $(OBJS) $(TARGET) $(TEST_TARGET) test_lexer.o
	@echo "Cleaned build artifacts"

# Install dependencies (for reference)
install-deps:
	@echo "Installing dependencies..."
	@echo "Ubuntu/Debian: sudo apt install libmicrohttpd-dev"
	@echo "macOS: brew install libmicrohttpd"
	@echo "Windows: use vcpkg or WSL"

# Phony targets
.PHONY: all clean run test install-deps

# Dependencies
server.o: server.c lexer.h cJSON.h
lexer.o: lexer.c lexer.h
cJSON.o: cJSON.c cJSON.h
test_lexer.o: test_lexer.c lexer.h

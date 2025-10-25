# Makefile for System Monitor (CPU + I/O Statistics)

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99 -D_POSIX_C_SOURCE=200809L -Isrc
LDFLAGS = -lm

# Directories
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = .

# Target executable
TARGET = $(BIN_DIR)/sysmon

# Source files
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/cpu_monitor.c \
          $(SRC_DIR)/io_monitor.c

# Object files
OBJECTS = $(OBJ_DIR)/main.o \
          $(OBJ_DIR)/cpu_monitor.o \
          $(OBJ_DIR)/io_monitor.o

# Default target
all: $(OBJ_DIR) $(TARGET)

# Create obj directory
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Build the executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	@echo "Clean complete"

# Install the program (requires sudo)
install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/
	@echo "Installed to /usr/local/bin/sysmon"

# Uninstall the program
uninstall:
	rm -f /usr/local/bin/sysmon
	@echo "Uninstalled sysmon"

# Run the program
run: $(TARGET)
	./$(TARGET)

# Run with all stats
run-all: $(TARGET)
	./$(TARGET) --all

# Run CPU monitoring
run-cpu: $(TARGET)
	./$(TARGET) --cpu-monitor 1

# Run I/O stats
run-io: $(TARGET)
	./$(TARGET) --io-all

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: clean all

# Show help
help:
	@echo "System Monitor - Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  make            - Build the program"
	@echo "  make clean      - Remove build artifacts"
	@echo "  make run        - Build and run the program"
	@echo "  make run-all    - Run with all statistics"
	@echo "  make run-cpu    - Run CPU monitoring mode"
	@echo "  make run-io     - Run I/O statistics"
	@echo "  make debug      - Build with debug symbols"
	@echo "  make install    - Install to /usr/local/bin (requires sudo)"
	@echo "  make uninstall  - Remove from /usr/local/bin"
	@echo "  make help       - Show this help message"

.PHONY: all clean install uninstall run run-all run-cpu run-io debug help

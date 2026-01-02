CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=c11
TARGET = benchmark
SRC = benchmark.c

# Windows-specific settings
ifeq ($(OS),Windows_NT)
    TARGET := $(TARGET).exe
    LDFLAGS = -static
else
    # Linux/macOS - need to link with -lrt for clock_gettime on older systems
    # Modern glibc includes it in libc, but linking won't hurt
    LDFLAGS = -lrt
endif

.PHONY: all clean run help

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET) $(TARGET).exe *.o

run: $(TARGET)
	./$(TARGET)

help:
	@echo "CPU Cache Benchmark Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make          - Build the benchmark executable"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make run      - Build and run the benchmark"
	@echo ""
	@echo "Example usage:"
	@echo "  ./$(TARGET) --benchmark all --format csv > results.csv"
	@echo "  ./$(TARGET) --benchmark stride --stride 16 --format json > results.json"


TARGET = benchmark

ifeq ($(OS),Windows_NT)
    # Creates portable .exe file 
    TARGET := $(TARGET).exe
    LDFLAGS = -static
else
    # Ensures older linux/mac support
    LDFLAGS = -lrt
endif

all: $(TARGET)

$(TARGET): benchmark.c
	gcc -O2 -Wall -Wextra -std=c11 -o $(TARGET) benchmark.c $(LDFLAGS)

clean:
	rm -f $(TARGET) $(TARGET).exe *.o





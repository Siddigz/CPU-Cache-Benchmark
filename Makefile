TARGET = benchmark

ifeq ($(OS),Windows_NT)
    # Creates portable .exe file 
    TARGET := $(TARGET).exe
    LDFLAGS = -static
    RM = del /Q
else
    # Ensures older linux/mac support
    LDFLAGS = -lrt
    RM = rm -f
endif

all: $(TARGET)

$(TARGET): benchmark.c
	gcc -O2 -Wall -Wextra -std=c11 -o $(TARGET) benchmark.c $(LDFLAGS)

clean:
	-$(RM) $(TARGET) *.o *.png *.csv

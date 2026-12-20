TARGET = benchmark

ifeq ($(OS),Windows_NT)
    # Creates portable .exe file 
    TARGET := $(TARGET).exe
    LDFLAGS = -static
    RM = del /Q
else
    # Older Linux needs librt for clock_gettime; macOS has no librt
    ifeq ($(shell uname -s),Linux)
        LDFLAGS = -lrt
    endif
    RM = rm -f
endif

all: $(TARGET)

# Vectorization is off so the results compare cache behaviour, not SIMD
$(TARGET): benchmark.c
	gcc -O2 -fno-tree-vectorize -Wall -Wextra -std=c11 -o $(TARGET) benchmark.c $(LDFLAGS)

clean:
	-$(RM) $(TARGET) *.o *.png *.csv

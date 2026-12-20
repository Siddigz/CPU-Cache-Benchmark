#ifndef _WIN32
// Linux
#define _POSIX_C_SOURCE 200809L 
#endif
#ifdef __APPLE__
// Exposes the QoS API, which _POSIX_C_SOURCE hides
#define _DARWIN_C_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stdarg.h>
#include <limits.h>

#ifdef _WIN32
// Windows
#include <windows.h>
#endif

#ifdef __APPLE__
#include <pthread.h>
#include <pthread/qos.h>
#endif

// Uses a round's sum and forces the next round to reload the data. This keeps the
// loops from being optimized away without a volatile sum, whose store/reload on
// every access would hide the cache latency being measured.
#if defined(_MSC_VER) && !defined(__clang__)
// MSVC has no inline asm on x64 and no flag to turn vectorization off
#include <intrin.h>
static volatile unsigned consume_sink;
#define CONSUME(value) do { consume_sink = (value); _ReadWriteBarrier(); } while (0)
#define NO_VECTOR __pragma(loop(no_vector))
#else
#define CONSUME(value) __asm__ volatile("" : : "r"(value) : "memory")
#define NO_VECTOR  // gcc and clang use -fno-tree-vectorize (see Makefile)
#endif

// xorshift64: rand() only returns 15 bits on Windows, too few to shuffle large arrays
static uint64_t rng_state = 88172645463325252ULL;
static size_t random_below(size_t bound) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (size_t)(rng_state % bound);
}

// Global file pointer for logging
static FILE *output_fp = NULL;

// Helper function to print to both stdout and file
void print_output(const char *format, ...) {
    va_list args;
    
    // Print to stdout
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    // Print to file if open
    if (output_fp != NULL) {
        va_start(args, format);
        vfprintf(output_fp, format, args);
        va_end(args);
    }
}

// Returns current time in nanoseconds
double now_ns(){
#ifdef _WIN32
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1e9 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
#endif
}

// Output format enum
typedef enum {
    OUTPUT_CSV,
    OUTPUT_JSON
} OutputFormat;

// Global settings
static OutputFormat output_format = OUTPUT_CSV;
static size_t default_size = 1024 * 1024;  // 1MB
static int default_iterations = 1000000;

// Benchmark 1: Sequential vs Random Access
void benchmark_sequential_random(size_t array_size, int iterations) {
    if (array_size == 0) {
        fprintf(stderr, "Error: array size must be greater than 0\n");
        return;
    }
    if (iterations <= 0) {
        fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
        return;
    }
    
    size_t len = array_size / sizeof(int);
    if (len == 0) {
        fprintf(stderr, "Error: array size too small (must be at least %zu bytes)\n", sizeof(int));
        return;
    }
    
    int *arr = (int*)malloc(array_size);
    
    // Initialize array
    for (size_t i = 0; i < len; i++) {
        arr[i] = (int)i;
    }
    
    // Initialize random indices
    size_t *random_indices = (size_t*)malloc(len * sizeof(size_t));
    for (size_t i = 0; i < len; i++) {
        random_indices[i] = i;
    }
    // Fisher-Yates shuffle
    for (size_t i = len - 1; i > 0; i--) {
        size_t j = random_below(i + 1);
        size_t temp = random_indices[i];
        random_indices[i] = random_indices[j];
        random_indices[j] = temp;
    }
    
    if (output_format == OUTPUT_JSON) {
        print_output("  {\n    \"type\": \"sequential-vs-random\",\n    \"array_size\": %zu,\n    \"iterations\": %d,\n    \"results\": [\n", array_size, iterations);
    }
    
    // Sequential access
    double start = now_ns();
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        NO_VECTOR
        for (size_t i = 0; i < len; i++) {
            sum += arr[i];
        }
        CONSUME(sum);
    }
    double end = now_ns();
    double sequential_ns = (end - start) / (iterations * len);
    
    if (output_format == OUTPUT_CSV) {
        print_output("sequential-vs-random,sequential,%zu,%d,%f\n", array_size, iterations, sequential_ns);
    } else {
        print_output("      {\"pattern\": \"sequential\", \"time_ns\": %f}", sequential_ns);
    }
    
    // Random access
    start = now_ns();
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        NO_VECTOR
        for (size_t i = 0; i < len; i++) {
            sum += arr[random_indices[i]];
        }
        CONSUME(sum);
    }
    end = now_ns();
    double random_ns = (end - start) / (iterations * len);
    
    if (output_format == OUTPUT_CSV) {
        print_output("sequential-vs-random,random,%zu,%d,%f\n", array_size, iterations, random_ns);
    } else {
        print_output(",\n      {\"pattern\": \"random\", \"time_ns\": %f}\n    ]\n  }", random_ns);
    }
    
    free(arr);
    free(random_indices);
}

// Benchmark 2: Stride Access
void benchmark_stride(size_t array_size, int stride, int iterations) {
    // Validate stride to prevent infinite loop
    if (stride <= 0) {
        fprintf(stderr, "Error: stride must be greater than 0 (got %d)\n", stride);
        return;
    }
    if (array_size == 0) {
        fprintf(stderr, "Error: array size must be greater than 0\n");
        return;
    }
    if (iterations <= 0) {
        fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
        return;
    }
    
    size_t len = array_size / sizeof(int);
    if (len == 0) {
        fprintf(stderr, "Error: array size too small (must be at least %zu bytes)\n", sizeof(int));
        return;
    }
    
    int *arr = (int*)malloc(array_size);
    
    // Initialize array
    for (size_t i = 0; i < len; i++) {
        arr[i] = (int)i;
    }
    
    double start = now_ns();
    
    size_t accesses = 0;
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        NO_VECTOR
        for (size_t i = 0; i < len; i += stride) {
            sum += arr[i];
            accesses++;
        }
        CONSUME(sum);
    }
    
    double end = now_ns();
    double stride_ns = (end - start) / accesses;
    
    if (output_format == OUTPUT_CSV) {
        print_output("stride,%d,%zu,%d,%f\n", stride, array_size, iterations, stride_ns);
    } else {
        print_output("  {\n    \"type\": \"stride\",\n    \"stride\": %d,\n    \"array_size\": %zu,\n    \"iterations\": %d,\n    \"time_ns\": %f\n  }", stride, array_size, iterations, stride_ns);
    }
    
    free(arr);
}

// Benchmark 3: Array of Structs vs Struct of Arrays
typedef struct {
    int x, y, z;
} Point;

void benchmark_aos_soa(size_t count, int iterations) {
    if (count == 0) {
        fprintf(stderr, "Error: count must be greater than 0\n");
        return;
    }
    if (iterations <= 0) {
        fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
        return;
    }
    
    // Array of Structs (AoS)
    Point *aos = (Point*)malloc(count * sizeof(Point));
    for (size_t i = 0; i < count; i++) {
        aos[i].x = (int)i;
        aos[i].y = (int)i * 2;
        aos[i].z = (int)i * 3;
    }
    
    double start = now_ns();
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        NO_VECTOR
        for (size_t i = 0; i < count; i++) {
            sum += aos[i].x;
        }
        CONSUME(sum);
    }
    double end = now_ns();
    double aos_ns = (end - start) / (iterations * count);
    
    free(aos);
    
    // Struct of Arrays (SoA)
    int *x_arr = (int*)malloc(count * sizeof(int));
    int *y_arr = (int*)malloc(count * sizeof(int));
    int *z_arr = (int*)malloc(count * sizeof(int));
    
    for (size_t i = 0; i < count; i++) {
        x_arr[i] = (int)i;
        y_arr[i] = (int)i * 2;
        z_arr[i] = (int)i * 3;
    }
    
    start = now_ns();
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        NO_VECTOR
        for (size_t i = 0; i < count; i++) {
            sum += x_arr[i];
        }
        CONSUME(sum);
    }
    end = now_ns();
    double soa_ns = (end - start) / (iterations * count);
    
    free(x_arr);
    free(y_arr);
    free(z_arr);
    
    if (output_format == OUTPUT_CSV) {
        print_output("aos-soa,aos,%zu,%d,%f\n", count * sizeof(Point), iterations, aos_ns);
        print_output("aos-soa,soa,%zu,%d,%f\n", count * sizeof(Point), iterations, soa_ns);
    } else {
        print_output("  {\n    \"type\": \"aos-soa\",\n    \"count\": %zu,\n    \"iterations\": %d,\n    \"results\": [\n", count, iterations);
        print_output("      {\"layout\": \"aos\", \"time_ns\": %f},\n", aos_ns);
        print_output("      {\"layout\": \"soa\", \"time_ns\": %f}\n    ]\n  }", soa_ns);
    }
}

// Benchmark 4: Pointer Chasing
typedef struct Node {
    struct Node* next;
    int data;
} Node;

void benchmark_pointer_chasing(size_t count, int iterations) {
    if (count == 0) {
        fprintf(stderr, "Error: count must be greater than 0\n");
        return;
    }
    if (iterations <= 0) {
        fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
        return;
    }
    
    Node *nodes = (Node*)malloc(count * sizeof(Node));
    
    // Create linked list with random order
    for (size_t i = 0; i < count; i++) {
        nodes[i].data = (int)i;
        nodes[i].next = NULL;
    }
    
    // Shuffle indices for pointer chasing
    size_t *indices = (size_t*)malloc(count * sizeof(size_t));
    for (size_t i = 0; i < count; i++) {
        indices[i] = i;
    }
    
    for (size_t i = count - 1; i > 0; i--) {
        size_t j = random_below(i + 1);
        size_t temp = indices[i];
        indices[i] = indices[j];
        indices[j] = temp;
    }
    
    // Create linked list
    for (size_t i = 0; i < count - 1; i++) {
        nodes[indices[i]].next = &nodes[indices[i + 1]];
    }
    nodes[indices[count - 1]].next = NULL;
    
    Node *head = &nodes[indices[0]];
    
    double start = now_ns();
    
    size_t chases = 0;
    for (int r = 0; r < iterations; r++) {
        unsigned sum = 0;
        Node *current = head;
        size_t steps = 0;
        while (current != NULL && steps < count) {
            sum += current->data;
            current = current->next;
            steps++;
            chases++;
        }
        CONSUME(sum);
    }
    
    double end = now_ns();
    double chase_ns = (end - start) / chases;
    
    if (output_format == OUTPUT_CSV) {
        print_output("pointer-chasing,none,%zu,%d,%f\n", count * sizeof(Node), iterations, chase_ns);
    } else {
        print_output("  {\n    \"type\": \"pointer-chasing\",\n    \"count\": %zu,\n    \"iterations\": %d,\n    \"time_ns\": %f\n  }", count, iterations, chase_ns);
    }
    
    free(nodes);
    free(indices);
}

// Rounds for an array size so every size touches the same number of bytes:
// small arrays run long enough to time, large ones don't take minutes
static int rounds_for(size_t size, int iterations) {
    uint64_t rounds = (uint64_t)iterations * 1048576 / size;
    if (rounds < 1) return 1;
    return rounds > INT_MAX ? INT_MAX : (int)rounds;
}

// Run comprehensive benchmark suite with multiple parameter values
void run_comprehensive_benchmarks(int iterations) {
    // Test sizes: 1KB to 128MB, to get past the last cache level (20MB L2 on an Apple M6)
    size_t sizes[] = {1024, 4096, 16384, 65536, 262144, 1048576, 4194304,
                      8388608, 16777216, 33554432, 67108864, 134217728};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    
    // Strides run over an array larger than the caches
    size_t stride_size = 67108864;
    // Test strides: 1, 2, 4, 8, 16, 32, 64, 128, 256
    int strides[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};
    int num_strides = sizeof(strides) / sizeof(strides[0]);
    
    if (output_format == OUTPUT_CSV) {
        print_output("benchmark,parameter,size,iterations,time_ns\n");
    } else {
        print_output("{\n  \"benchmarks\": [\n");
    }
    
    bool first = true;
    
    // Sequential vs Random with different sizes
    for (int i = 0; i < num_sizes; i++) {
        if (!first && output_format == OUTPUT_JSON) print_output(",\n");
        benchmark_sequential_random(sizes[i], rounds_for(sizes[i], iterations));
        first = false;
    }
    
    // Stride with different stride values
    for (int i = 0; i < num_strides; i++) {
        if (!first && output_format == OUTPUT_JSON) print_output(",\n");
        benchmark_stride(stride_size, strides[i], rounds_for(stride_size, iterations));
        first = false;
    }
    
    // AoS vs SoA with different sizes
    for (int i = 0; i < num_sizes; i++) {
        size_t count = sizes[i] / sizeof(Point);
        if (count > 0) {
            if (!first && output_format == OUTPUT_JSON) print_output(",\n");
            benchmark_aos_soa(count, rounds_for(sizes[i], iterations));
            first = false;
        }
    }
    
    // Pointer Chasing with different sizes
    for (int i = 0; i < num_sizes; i++) {
        size_t count = sizes[i] / sizeof(Node);
        if (count > 0) {
            if (!first && output_format == OUTPUT_JSON) print_output(",\n");
            benchmark_pointer_chasing(count, rounds_for(sizes[i], iterations));
            first = false;
        }
    }
    
    if (output_format == OUTPUT_JSON) {
        print_output("\n  ]\n}\n");
    }
}

// CLI argument parsing
void print_usage(const char* prog_name) {
    printf("Usage: %s [OPTIONS]\n", prog_name);
    printf("Options:\n");
    printf("  --benchmark <name>    Benchmark to run: sequential, stride, aos-soa, pointer-chasing, all (default: all)\n");
    printf("  --size <bytes>        Array size in bytes (default: 1048576 = 1MB)\n");
    printf("  --stride <n>          Stride value for stride benchmark (default: 1)\n");
    printf("  --iterations <n>      Number of iterations (default: 1000000)\n");
    printf("                        With --comprehensive: passes over 1MB, scaled for other sizes (default: 1000)\n");
    printf("  --format <csv|json>   Output format (default: csv)\n");
    printf("  --output <file>       Write output to file (default: stdout)\n");
    printf("  --comprehensive       Run comprehensive test suite with multiple sizes/strides\n");
    printf("  --help                Show this help message\n");
}

int main(int argc, char *argv[]) {
    const char* benchmark = "all";
    size_t size = default_size;
    int stride = 1;
    int iterations = default_iterations;
    bool comprehensive = false;
    bool iterations_set = false;

#ifdef __APPLE__
    // Ask for the fastest cores; macOS has no way to pin a thread to one
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
    const char* output_file = NULL;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--benchmark") == 0 && i + 1 < argc) {
            benchmark = argv[++i];
        } else if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) {
            size = (size_t)atoll(argv[++i]);
        } else if (strcmp(argv[i], "--stride") == 0 && i + 1 < argc) {
            stride = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--iterations") == 0 && i + 1 < argc) {
            iterations = atoi(argv[++i]);
            iterations_set = true;
        } else if (strcmp(argv[i], "--format") == 0 && i + 1 < argc) {
            if (strcmp(argv[i + 1], "json") == 0) {
                output_format = OUTPUT_JSON;
            } else {
                output_format = OUTPUT_CSV;
            }
            i++;
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_file = argv[++i];
        } else if (strcmp(argv[i], "--comprehensive") == 0) {
            comprehensive = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    // If comprehensive mode, set defaults and run comprehensive suite
    if (comprehensive) {
        // Use lower default iterations for comprehensive mode (1000 instead of 1M)
        // This prevents extremely long runtimes since we're running 45 tests
        if (!iterations_set) {
            iterations = 1000;
        } else if (iterations > 10000) {
            fprintf(stderr, "Warning: Using %d iterations in comprehensive mode will take a very long time (45 tests total)\n", iterations);
            fprintf(stderr, "Consider using --iterations 1000 for faster results\n");
        }
        if (iterations <= 0) {
            fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
            return 1;
        }
        // Default output file for comprehensive mode
        if (output_file == NULL) {
            output_file = "results.csv";
        }
        
        // Open file for logging but don't redirect stdout
        if (output_file != NULL) {
            output_fp = fopen(output_file, "w");
            if (output_fp == NULL) {
                fprintf(stderr, "Error: Cannot open output file '%s' for writing\n", output_file);
                return 1;
            }
        }
        
        run_comprehensive_benchmarks(iterations);
        
        if (output_fp) {
            fclose(output_fp);
            output_fp = NULL;
        }
        
        printf("\nDone.\n");
        return 0;
    }
    
    // Open output file if specified (for non-comprehensive mode)
    if (output_file != NULL) {
        output_fp = fopen(output_file, "w");
        if (output_fp == NULL) {
            fprintf(stderr, "Error: Cannot open output file '%s' for writing\n", output_file);
            return 1;
        }
    }
    
    // Validate input parameters for normal mode
    if (size == 0) {
        fprintf(stderr, "Error: size must be greater than 0 (got %zu)\n", size);
        return 1;
    }
    if (stride <= 0) {
        fprintf(stderr, "Error: stride must be greater than 0 (got %d)\n", stride);
        return 1;
    }
    if (iterations <= 0) {
        fprintf(stderr, "Error: iterations must be greater than 0 (got %d)\n", iterations);
        return 1;
    }
    
    // Validate benchmark name
    bool valid_benchmark = (strcmp(benchmark, "sequential") == 0 ||
                            strcmp(benchmark, "stride") == 0 ||
                            strcmp(benchmark, "aos-soa") == 0 ||
                            strcmp(benchmark, "pointer-chasing") == 0 ||
                            strcmp(benchmark, "all") == 0);
    
    if (!valid_benchmark) {
        fprintf(stderr, "Error: invalid benchmark name '%s'\n", benchmark);
        fprintf(stderr, "Valid benchmarks: sequential, stride, aos-soa, pointer-chasing, all\n");
        return 1;
    }
    
    if (output_format == OUTPUT_JSON) {
        print_output("{\n  \"benchmarks\": [\n");
    } else {
        // CSV header
        print_output("benchmark,parameter,size,iterations,time_ns\n");
    }
    
    bool first = true;
    
    // Run benchmarks
    if (strcmp(benchmark, "sequential") == 0 || strcmp(benchmark, "all") == 0) {
        if (!first && output_format == OUTPUT_JSON) print_output(",\n");
        benchmark_sequential_random(size, iterations);
        first = false;
    }
    
    if (strcmp(benchmark, "stride") == 0 || strcmp(benchmark, "all") == 0) {
        if (!first && output_format == OUTPUT_JSON) print_output(",\n");
        benchmark_stride(size, stride, iterations);
        first = false;
    }
    
    if (strcmp(benchmark, "aos-soa") == 0 || strcmp(benchmark, "all") == 0) {
        size_t count = size / sizeof(Point);
        if (count > 0) {
            if (!first && output_format == OUTPUT_JSON) print_output(",\n");
            benchmark_aos_soa(count, iterations);
            first = false;
        } else {
            fprintf(stderr, "Warning: size too small for aos-soa benchmark (need at least %zu bytes)\n", sizeof(Point));
        }
    }
    
    if (strcmp(benchmark, "pointer-chasing") == 0 || strcmp(benchmark, "all") == 0) {
        size_t count = size / sizeof(Node);
        if (count > 0) {
            if (!first && output_format == OUTPUT_JSON) print_output(",\n");
            benchmark_pointer_chasing(count, iterations);
            first = false;
        } else {
            fprintf(stderr, "Warning: size too small for pointer-chasing benchmark (need at least %zu bytes)\n", sizeof(Node));
        }
    }
    
    if (output_format == OUTPUT_JSON) {
        print_output("\n  ]\n}\n");
    }
    

    print_output("\nDone.\n");
    
    if (output_fp) {
        fclose(output_fp);
    }
    
    return 0;
}

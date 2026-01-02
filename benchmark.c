#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#endif

// Cross-platform high-resolution timing
double now_ns() {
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
    size_t len = array_size / sizeof(int);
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
    srand(time(NULL));
    for (size_t i = len - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
        size_t temp = random_indices[i];
        random_indices[i] = random_indices[j];
        random_indices[j] = temp;
    }
    
    if (output_format == OUTPUT_JSON) {
        printf("  {\n    \"type\": \"sequential-vs-random\",\n    \"array_size\": %zu,\n    \"iterations\": %d,\n    \"results\": [\n", array_size, iterations);
    }
    
    // Sequential access
    volatile int sum = 0;
    double start = now_ns();
    for (int r = 0; r < iterations; r++) {
        for (size_t i = 0; i < len; i++) {
            sum += arr[i];
        }
    }
    double end = now_ns();
    double sequential_ns = (end - start) / (iterations * len);
    
    if (output_format == OUTPUT_CSV) {
        printf("sequential-vs-random,sequential,%zu,%d,%f\n", array_size, iterations, sequential_ns);
    } else {
        printf("      {\"pattern\": \"sequential\", \"time_ns\": %f}", sequential_ns);
    }
    
    // Random access
    sum = 0;
    start = now_ns();
    for (int r = 0; r < iterations; r++) {
        for (size_t i = 0; i < len; i++) {
            sum += arr[random_indices[i]];
        }
    }
    end = now_ns();
    double random_ns = (end - start) / (iterations * len);
    
    if (output_format == OUTPUT_CSV) {
        printf("sequential-vs-random,random,%zu,%d,%f\n", array_size, iterations, random_ns);
    } else {
        printf(",\n      {\"pattern\": \"random\", \"time_ns\": %f}\n    ]\n  }", random_ns);
    }
    
    free(arr);
    free(random_indices);
}

// Benchmark 2: Stride Access
void benchmark_stride(size_t array_size, int stride, int iterations) {
    size_t len = array_size / sizeof(int);
    int *arr = (int*)malloc(array_size);
    
    // Initialize array
    for (size_t i = 0; i < len; i++) {
        arr[i] = (int)i;
    }
    
    volatile int sum = 0;
    double start = now_ns();
    
    size_t accesses = 0;
    for (int r = 0; r < iterations; r++) {
        for (size_t i = 0; i < len; i += stride) {
            sum += arr[i];
            accesses++;
        }
    }
    
    double end = now_ns();
    double stride_ns = (end - start) / accesses;
    
    if (output_format == OUTPUT_CSV) {
        printf("stride,%d,%zu,%d,%f\n", stride, array_size, iterations, stride_ns);
    } else {
        printf("  {\n    \"type\": \"stride\",\n    \"stride\": %d,\n    \"array_size\": %zu,\n    \"iterations\": %d,\n    \"time_ns\": %f\n  }", stride, array_size, iterations, stride_ns);
    }
    
    free(arr);
}

// Benchmark 3: Array of Structs vs Struct of Arrays
typedef struct {
    int x, y, z;
} Point;

void benchmark_aos_soa(size_t count, int iterations) {
    // Array of Structs (AoS)
    Point *aos = (Point*)malloc(count * sizeof(Point));
    for (size_t i = 0; i < count; i++) {
        aos[i].x = (int)i;
        aos[i].y = (int)i * 2;
        aos[i].z = (int)i * 3;
    }
    
    volatile int sum = 0;
    double start = now_ns();
    for (int r = 0; r < iterations; r++) {
        for (size_t i = 0; i < count; i++) {
            sum += aos[i].x;
        }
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
    
    sum = 0;
    start = now_ns();
    for (int r = 0; r < iterations; r++) {
        for (size_t i = 0; i < count; i++) {
            sum += x_arr[i];
        }
    }
    end = now_ns();
    double soa_ns = (end - start) / (iterations * count);
    
    free(x_arr);
    free(y_arr);
    free(z_arr);
    
    if (output_format == OUTPUT_CSV) {
        printf("aos-soa,aos,%zu,%d,%f\n", count * sizeof(Point), iterations, aos_ns);
        printf("aos-soa,soa,%zu,%d,%f\n", count * sizeof(Point), iterations, soa_ns);
    } else {
        printf("  {\n    \"type\": \"aos-soa\",\n    \"count\": %zu,\n    \"iterations\": %d,\n    \"results\": [\n", count, iterations);
        printf("      {\"layout\": \"aos\", \"time_ns\": %f},\n", aos_ns);
        printf("      {\"layout\": \"soa\", \"time_ns\": %f}\n    ]\n  }", soa_ns);
    }
}

// Benchmark 4: Pointer Chasing
typedef struct Node {
    struct Node* next;
    int data;
} Node;

void benchmark_pointer_chasing(size_t count, int iterations) {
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
    
    srand(time(NULL));
    for (size_t i = count - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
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
    
    volatile int sum = 0;
    double start = now_ns();
    
    size_t chases = 0;
    for (int r = 0; r < iterations; r++) {
        Node *current = head;
        size_t steps = 0;
        while (current != NULL && steps < count) {
            sum += current->data;
            current = current->next;
            steps++;
            chases++;
        }
    }
    
    double end = now_ns();
    double chase_ns = (end - start) / chases;
    
    if (output_format == OUTPUT_CSV) {
        printf("pointer-chasing,none,%zu,%d,%f\n", count * sizeof(Node), iterations, chase_ns);
    } else {
        printf("  {\n    \"type\": \"pointer-chasing\",\n    \"count\": %zu,\n    \"iterations\": %d,\n    \"time_ns\": %f\n  }", count, iterations, chase_ns);
    }
    
    free(nodes);
    free(indices);
}

// CLI argument parsing
void print_usage(const char* prog_name) {
    printf("Usage: %s [OPTIONS]\n", prog_name);
    printf("Options:\n");
    printf("  --benchmark <name>    Benchmark to run: sequential, stride, aos-soa, pointer-chasing, all (default: all)\n");
    printf("  --size <bytes>        Array size in bytes (default: 1048576 = 1MB)\n");
    printf("  --stride <n>          Stride value for stride benchmark (default: 1)\n");
    printf("  --iterations <n>      Number of iterations (default: 1000000)\n");
    printf("  --format <csv|json>   Output format (default: csv)\n");
    printf("  --help                Show this help message\n");
}

int main(int argc, char *argv[]) {
    const char* benchmark = "all";
    size_t size = default_size;
    int stride = 1;
    int iterations = default_iterations;
    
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
        } else if (strcmp(argv[i], "--format") == 0 && i + 1 < argc) {
            if (strcmp(argv[i + 1], "json") == 0) {
                output_format = OUTPUT_JSON;
            } else {
                output_format = OUTPUT_CSV;
            }
            i++;
        } else if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    if (output_format == OUTPUT_JSON) {
        printf("{\n  \"benchmarks\": [\n");
    } else {
        // CSV header
        printf("benchmark,parameter,size,iterations,time_ns\n");
    }
    
    bool first = true;
    
    // Run benchmarks
    if (strcmp(benchmark, "sequential") == 0 || strcmp(benchmark, "all") == 0) {
        if (!first && output_format == OUTPUT_JSON) printf(",\n");
        benchmark_sequential_random(size, iterations);
        first = false;
    }
    
    if (strcmp(benchmark, "stride") == 0 || strcmp(benchmark, "all") == 0) {
        if (!first && output_format == OUTPUT_JSON) printf(",\n");
        benchmark_stride(size, stride, iterations);
        first = false;
    }
    
    if (strcmp(benchmark, "aos-soa") == 0 || strcmp(benchmark, "all") == 0) {
        size_t count = size / sizeof(Point);
        if (!first && output_format == OUTPUT_JSON) printf(",\n");
        benchmark_aos_soa(count, iterations);
        first = false;
    }
    
    if (strcmp(benchmark, "pointer-chasing") == 0 || strcmp(benchmark, "all") == 0) {
        size_t count = size / sizeof(Node);
        if (!first && output_format == OUTPUT_JSON) printf(",\n");
        benchmark_pointer_chasing(count, iterations);
        first = false;
    }
    
    if (output_format == OUTPUT_JSON) {
        printf("\n  ]\n}\n");
    }
    
    return 0;
}

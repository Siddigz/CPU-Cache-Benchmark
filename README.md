# CPU Cache Benchmark Visualizer

A comprehensive CPU cache performance benchmarking suite that measures cache behavior across different memory access patterns. The benchmarks are implemented in C for precise memory control, with Python visualization tools for analysis.

## Features

- **4 Core Benchmarks:**
  - **Sequential vs Random Access** - Demonstrates spatial locality and why sequential memory accesses are faster
  - **Stride Access** - Shows how cache lines affect performance when skipping memory locations
  - **Array of Structs vs Struct of Arrays** - Demonstrates how data layout influences cache efficiency
  - **Pointer Chasing** - Highlights cache misses when following linked structures

- **Parameterized Tests** - Vary array sizes, strides, iterations, and access patterns
- **Comprehensive Test Suite** - Run multiple tests automatically with `--comprehensive` flag
- **Cross-Platform** - Works on Windows and Linux/macOS with automatic platform detection
- **Multiple Output Formats** - CSV and JSON output for flexible analysis
- **Python Visualization** - Generate graphs and plots from benchmark results

## Building

### Prerequisites

- C compiler (GCC, Clang, or MSVC)
- Make (optional, for using Makefile)
- Python 3.7+ (for visualization)
- Python packages: matplotlib and numpy (install via pip or venv)

### Compilation

**Using Make:**
```bash
make
```

**Manual compilation (Windows):**
```bash
gcc -O2 -Wall -std=c11 -o benchmark.exe benchmark.c
```

**Manual compilation (Linux/macOS):**
```bash
gcc -O2 -Wall -std=c11 -o benchmark benchmark.c -lrt
```

## Usage

### Running Benchmarks

**Run all benchmarks with default settings:**
```bash
./benchmark --format csv > results.csv
```

**Run a specific benchmark:**
```bash
./benchmark --benchmark sequential --size 1048576 --iterations 1000000 --format csv
```

**Run with JSON output:**
```bash
./benchmark --benchmark all --format json > results.json
```

**Run stride benchmark with custom stride:**
```bash
./benchmark --benchmark stride --stride 16 --size 1048576 --format csv
```

**Run comprehensive test suite (multiple sizes/strides automatically):**
```bash
# Automatically creates results.csv (default)
./benchmark --comprehensive

# Or specify custom output file
./benchmark --comprehensive --output my_results.csv

# Or use shell redirection
./benchmark --comprehensive > custom_file.csv
```

This automatically runs:
- Sequential vs Random: 7 different sizes (1KB to 4MB)
- Stride: 9 different stride values (1, 2, 4, 8, 16, 32, 64, 128, 256)
- AoS vs SoA: 7 different sizes
- Pointer Chasing: 7 different sizes

Total: 45 data points for comprehensive visualizations.

### Command-Line Options

- `--benchmark <name>` - Select benchmark: `sequential`, `stride`, `aos-soa`, `pointer-chasing`, or `all` (default: `all`)
- `--size <bytes>` - Array/data size in bytes (default: 1048576 = 1MB)
- `--stride <n>` - Stride value for stride benchmark (default: 1)
- `--iterations <n>` - Number of iterations (default: 1000000)
- `--format <csv|json>` - Output format (default: `csv`)
- `--output <file>` - Write output to file (default: stdout)
- `--comprehensive` - Run comprehensive test suite with multiple sizes/strides automatically
- `--help` - Show help message

### Visualization

**Set up Python virtual environment (recommended):**
```bash
python3 -m venv venv
./venv/bin/pip install matplotlib numpy
```

**Or install Python dependencies globally:**
```bash
pip install matplotlib numpy
```

**Visualize all benchmarks (using venv):**
```bash
./venv/bin/python visualize.py results.csv --benchmark all --output plots
```

**Or without venv:**
```bash
python visualize.py results.csv --benchmark all --output plots
```

**Visualize a specific benchmark:**
```bash
./venv/bin/python visualize.py results.csv --benchmark sequential --output sequential_plot.png
```

**Visualize from JSON:**
```bash
./venv/bin/python visualize.py results.json --benchmark stride
```

### Visualization Options

- `input_file` - Input CSV or JSON file with benchmark results (required)
- `--benchmark <name>` - Which benchmark to visualize: `sequential`, `stride`, `aos-soa`, `pointer-chasing`, or `all` (default: `all`)
- `--output <file>` - Output file for plot (default: display interactively)

## Benchmark Explanations

### 1. Sequential vs Random Access

**What it measures:** Spatial locality and cache line utilization

**How it works:**
- Sequential: Accesses array elements in order (0, 1, 2, 3, ...)
- Random: Accesses array elements in shuffled order

**Expected results:** Sequential access is significantly faster because:
- Cache lines are loaded in 64-byte chunks
- Sequential access maximizes cache line reuse
- Random access causes frequent cache misses

**Example:**
```bash
./benchmark --benchmark sequential --size 1048576 --format csv
```

### 2. Stride Access

**What it measures:** Cache line utilization with varying stride distances

**How it works:**
- Accesses array elements with a fixed stride (1, 2, 4, 8, 16, 32, 64, 128, etc.)
- Smaller strides utilize cache lines better

**Expected results:**
- Stride 1: Best performance (full cache line utilization)
- Stride 64: Poor performance (one element per cache line)
- Larger strides: Performance degrades as cache misses increase

**Example:**
```bash
./benchmark --benchmark stride --stride 16 --size 1048576 --format csv
```

### 3. Array of Structs vs Struct of Arrays

**What it measures:** Data layout impact on cache efficiency

**How it works:**
- **AoS (Array of Structs):** `struct {int x, y, z;} points[N];`
- **SoA (Struct of Arrays):** `int x[N], y[N], z[N];`
- Accesses only one field across all elements

**Expected results:**
- SoA is typically faster when accessing one field because:
  - Better spatial locality (contiguous memory)
  - More cache-friendly data access pattern
- AoS is better when accessing all fields together

**Example:**
```bash
./benchmark --benchmark aos-soa --size 1048576 --format csv
```

### 4. Pointer Chasing

**What it measures:** Cache miss penalties for indirect memory access

**How it works:**
- Creates a linked list with nodes scattered in memory
- Follows pointers through the linked structure
- Each dereference may cause a cache miss

**Expected results:**
- Much slower than sequential access
- Performance degrades as data size exceeds cache levels
- Demonstrates why pointer-heavy data structures can be slow

**Example:**
```bash
./benchmark --benchmark pointer-chasing --size 1048576 --format csv
```

## Output Formats

### CSV Format

Simple comma-separated values, easy to import into spreadsheets:

```csv
benchmark,parameter,size,iterations,time_ns
sequential-vs-random,sequential,1048576,1000000,0.523
sequential-vs-random,random,1048576,1000000,12.345
stride,16,1048576,1000000,1.234
```

### JSON Format

Structured format with metadata:

```json
{
  "benchmarks": [
    {
      "type": "sequential-vs-random",
      "array_size": 1048576,
      "iterations": 1000000,
      "results": [
        {"pattern": "sequential", "time_ns": 0.523},
        {"pattern": "random", "time_ns": 12.345}
      ]
    }
  ]
}
```

## Technical Details

- **Timing:** High-resolution timing using platform-specific APIs:
  - Windows: `QueryPerformanceCounter()` (nanosecond precision)
  - Linux/macOS: `clock_gettime(CLOCK_MONOTONIC)` (nanosecond precision)
- **Memory:** Full control over memory layout using standard C allocation
- **Portability:** Cross-platform conditional compilation (#ifdef)
- **Optimization:** Compiled with `-O2` for realistic performance measurements

## Example Workflow

1. **Run benchmarks:**
   ```bash
   make
   ./benchmark --benchmark all --format csv > results.csv
   ```

   **Or run comprehensive test suite for more data points:**
   ```bash
   ./benchmark --comprehensive --iterations 1000 --format csv > results.csv
   ```

2. **Visualize results:**
   ```bash
   # Using virtual environment (recommended)
   ./venv/bin/python visualize.py results.csv --benchmark all --output cache_benchmarks
   
   # Or without venv
   python visualize.py results.csv --benchmark all --output cache_benchmarks
   ```

3. **Analyze patterns:**
   - Look for performance cliffs at cache boundaries (L1, L2, L3)
   - Compare sequential vs random access times
   - Observe stride impact on cache line utilization

## License

This project is provided as-is for educational and research purposes.

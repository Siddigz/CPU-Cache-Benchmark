# CPU Cache Benchmark Visualizer

A comprehensive CPU cache performance benchmarking suite that measures cache behavior across different memory access patterns. The benchmarks are implemented in C for precise memory control, with Python visualization tools for analysis.

## Features

- **4 Core Benchmarks:**
  - **Sequential vs Random Access** - Demonstrates spatial locality and why sequential memory accesses are faster
  - **Stride Access** - Shows how cache lines affect performance when skipping memory locations
  - **Array of Structs vs Struct of Arrays** - Demonstrates how data layout influences cache efficiency
  - **Pointer Chasing** - Highlights cache misses when following linked structures

- **Smart Visualization**
  - **Automatic Hardware Detection** - Automatically detects your CPU model, L1/L2/L3 cache sizes, and OS
  - **Statistical Analysis** - Calculates mean, median, and standard deviation for performance metrics
  - **Annotated Plots** - Visualizes cache boundaries directly on performance graphs

- **Flexible & Portable**
  - **Cross-Platform** - Works on Windows, Linux, and macOS
  - **Parameterized Tests** - Vary array sizes, strides, iterations, and access patterns
  - **Multiple Output Formats** - CSV and JSON output for flexible analysis

## Example Results

The same suite (`./benchmark --comprehensive`) on two laptops, both plugged in. Every result is time per access, so lower is better. Dashed lines on the pointer chasing and random access charts mark where each cache level ends.

| | Apple M6 | AMD Ryzen 7 6800HS |
|---|---|---|
| OS | macOS 27.3 | Windows 11 |
| Compiler | Apple clang | MSVC |
| L1 data cache | 128 KB (fastest cores) | 32 KB per core |
| L2 | 20 MB, shared by the core cluster | 512 KB per core |
| L3 | none reported by macOS | 16 MB |
| Runs | median of 5 | 1 |

Small differences, especially below 1 ns, may come from the compilers or run-to-run noise. Battery power saving matters too: in Low Power Mode, the M6 took about twice as long in most tests.

### Pointer Chasing
![Pointer Chasing: Apple M6 and Ryzen 7 6800HS](/Example%20results/compare_pointer_chasing.png)

Latency steps up as the data outgrows each cache. The gap is widest at 64 KB and 1 MB, sizes that still fit in the M6's L1 or L2 but have outgrown the same level on the Ryzen. It is smallest in main memory.

<details>
<summary>All values (ns per access)</summary>

| Size | M6 | Ryzen |
|---|---:|---:|
| 1 KB | 0.45 | 1.32 |
| 4 KB | 0.76 | 1.23 |
| 16 KB | 0.76 | 1.22 |
| 64 KB | 0.78 | 2.56 |
| 256 KB | 2.28 | 3.49 |
| 1 MB | 3.08 | 10.0 |
| 4 MB | 6.48 | 15.2 |
| 8 MB | 9.39 | 21.1 |
| 16 MB | 21.3 | 50.6 |
| 32 MB | 58.9 | 86.9 |
| 64 MB | 83.8 | 106.1 |
| 128 MB | 91.5 | 114.3 |

</details>

### Sequential vs Random Access
![Sequential vs Random Access: Apple M6 and Ryzen 7 6800HS](/Example%20results/compare_sequential.png)

Sequential access stays nearly flat at every size because the hardware prefetcher keeps up. At 128 MB, random access is about 13 times slower than sequential on the M6 and 21 times slower on the Ryzen.

<details>
<summary>All values (ns per access)</summary>

| Size | M6 sequential | Ryzen sequential | M6 random | Ryzen random |
|---|---:|---:|---:|---:|
| 1 KB | 0.26 | 0.21 | 0.24 | 0.39 |
| 4 KB | 0.24 | 0.18 | 0.24 | 0.33 |
| 16 KB | 0.23 | 0.16 | 0.24 | 0.58 |
| 64 KB | 0.22 | 0.28 | 0.25 | 0.60 |
| 256 KB | 0.22 | 0.17 | 0.43 | 0.65 |
| 1 MB | 0.23 | 0.19 | 0.48 | 0.87 |
| 4 MB | 0.23 | 0.23 | 0.60 | 1.26 |
| 8 MB | 0.23 | 0.20 | 0.66 | 2.61 |
| 16 MB | 0.24 | 0.25 | 0.77 | 2.74 |
| 32 MB | 0.24 | 0.29 | 1.98 | 4.66 |
| 64 MB | 0.23 | 0.26 | 2.54 | 5.10 |
| 128 MB | 0.23 | 0.27 | 3.10 | 5.62 |

</details>

### Stride Access
![Stride Access: Apple M6 and Ryzen 7 6800HS](/Example%20results/compare_stride.png)

Larger strides use less of each cache line. On the M6 the time jumps at a stride of 32 ints, which is 128 bytes, its cache line size.

<details>
<summary>All values (ns per access)</summary>

| Stride | M6 | Ryzen |
|---|---:|---:|
| 1 | 0.26 | 0.35 |
| 2 | 0.26 | 0.46 |
| 4 | 0.27 | 0.84 |
| 8 | 0.42 | 1.40 |
| 16 | 0.77 | 2.22 |
| 32 | 3.41 | 3.64 |
| 64 | 3.57 | 4.02 |
| 128 | 3.05 | 4.48 |
| 256 | 2.31 | 4.33 |

</details>

### Data Layout (AoS vs SoA)
![Data Layout (AoS vs SoA): Apple M6 and Ryzen 7 6800HS](/Example%20results/compare_aos_soa.png)

Reading one field from an array of structs wastes most of each cache line. From 16 MB up, that makes AoS about twice as slow as SoA on the Ryzen, while the M6 shows little difference.

<details>
<summary>All values (ns per access)</summary>

| Size | M6 AoS | Ryzen AoS | M6 SoA | Ryzen SoA |
|---|---:|---:|---:|---:|
| 1 KB | 0.23 | 0.24 | 0.23 | 0.18 |
| 4 KB | 0.25 | 0.23 | 0.25 | 0.17 |
| 16 KB | 0.23 | 0.21 | 0.24 | 0.16 |
| 64 KB | 0.24 | 0.24 | 0.23 | 0.15 |
| 256 KB | 0.23 | 0.24 | 0.23 | 0.16 |
| 1 MB | 0.25 | 0.25 | 0.23 | 0.15 |
| 4 MB | 0.24 | 0.25 | 0.23 | 0.18 |
| 8 MB | 0.25 | 0.26 | 0.23 | 0.18 |
| 16 MB | 0.24 | 0.40 | 0.24 | 0.18 |
| 32 MB | 0.25 | 0.53 | 0.24 | 0.21 |
| 64 MB | 0.26 | 0.55 | 0.23 | 0.27 |
| 128 MB | 0.25 | 0.55 | 0.24 | 0.25 |

</details>

### Earlier Results on Debian

The same Ryzen 7 6800HS laptop running **Debian GNU/Linux 13 (trixie)**. These come from an earlier version of the benchmark that kept a `volatile` running sum, stopped at 4 MB and ran the stride test on a 1 MB array instead of 64 MB. Compare them with the results above only loosely, and not at all for stride.

<details>
<summary>Debian plots</summary>

![Pointer chasing on Debian](/Example%20results/plots_pointer_chasing.png)

![Sequential vs random access on Debian](/Example%20results/plots_sequential.png)

![Stride access on Debian](/Example%20results/plots_stride.png)

![AoS vs SoA on Debian](/Example%20results/plots_aos_soa.png)

</details>

## Quick Start

### 1. Build
```bash
# Windows with gcc (no make)
gcc -O2 -fno-tree-vectorize -Wall -std=c11 -o benchmark.exe benchmark.c

# Windows with Visual Studio, from the "x64 Native Tools Command Prompt"
cl /O2 /W3 /std:c11 /D_CRT_SECURE_NO_WARNINGS benchmark.c

# Linux/macOS
make
# or: gcc -O2 -fno-tree-vectorize -Wall -std=c11 -o benchmark benchmark.c   (older Linux: add -lrt)
```

### 2. Run Benchmarks
Run the comprehensive suite to generate data across all sizes and patterns:
```bash
./benchmark --comprehensive --output results.csv
```

### 3. Visualize
Generate plots from your results:
```bash
# Create and activate virtual environment (recommended)
# Windows
python -m venv venv
venv\Scripts\activate

# Linux/macOS
python3 -m venv venv
source venv/bin/activate

# Install dependencies
pip install -r requirements.txt

# Generate plots
# Windows
python visualize.py results.csv --output plots

# Linux/macOS
python3 visualize.py results.csv --output plots
```
This will create `plots_sequential.png`, `plots_pointer_chasing.png`, etc.

## Detailed Usage

### CLI Options (`benchmark`)

```text
Usage: ./benchmark [OPTIONS]

Options:
  --benchmark <name>    Benchmark to run: sequential, stride, aos-soa, pointer-chasing, all (default: all)
  --size <bytes>        Array size in bytes (default: 1048576 = 1MB)
  --stride <n>          Stride value for stride benchmark (default: 1)
  --iterations <n>      Number of iterations (default: 1000000)
                        With --comprehensive: passes over 1MB, scaled for other sizes (default: 1000)
  --format <csv|json>   Output format (default: csv)
  --output <file>       Write output to file (default: stdout)
  --comprehensive       Run comprehensive test suite with multiple sizes/strides
  --help                Show this help message
```

### Visualization Options (`visualize.py`)

```text
Usage: python visualize.py input_file [OPTIONS]

Arguments:
  input_file            Input CSV or JSON file with benchmark results

Options:
  --benchmark <name>    Which benchmark to visualize (default: all)
  --output <file>       Output file prefix for plots (default: display interactively)
```

## Benchmark Explanations

### 1. Sequential vs Random Access
**What it measures:** Spatial locality and cache line utilization.
- **Sequential:** Accesses array elements in order `(0, 1, 2, 3...)`. Maximizes cache line reuse.
- **Random:** Accesses elements in shuffled order. Causes frequent cache misses.

### 2. Stride Access
**What it measures:** How cache efficiency drops as memory access "skips" over data.
- Accesses elements with a fixed stride `(1, 2, 4, 8, 16...)`.
- Larger strides mean fewer useful data items are loaded per cache line fetch.

### 3. AoS vs SoA (Data Layout)
**What it measures:** The impact of data structure layout on cache efficiency.
- **AoS (Array of Structs):** `struct {int x, y, z;} points[N];` - Good for accessing all fields of one object.
- **SoA (Struct of Arrays):** `int x[N], y[N], z[N];` - Better for SIMD and accessing single fields across many objects.

### 4. Pointer Chasing
**What it measures:** Pure latency of memory accesses (pointer walking).
- Creates a linked list with nodes scattered randomly in memory.
- Walking the list requires waiting for each memory fetch to complete before knowing the address of the next node.
- This serial dependency makes it extremely sensitive to latency and practically eliminates instruction-level parallelism.

## Technical Details

- **Timing:** Uses high-resolution platform APIs (`QueryPerformanceCounter` on Windows, `clock_gettime` on POSIX).
- **Compilation:** `-O2` optimization level ensures realistic code generation while preventing the compiler from optimizing away the memory accesses entirely (a compiler barrier consumes each round's result). Auto-vectorization is turned off so the results compare cache behaviour, not SIMD.
- **Hardware Detection:** Python script uses `platform`, `subprocess` (PowerShell on Windows, `sysctl` on macOS, `/sys` on Linux) to detect exact hardware specifications. On Apple Silicon it uses the fastest core type's caches and shows no L3, because macOS does not report one.

## License

This project is open source and provided for educational and research purposes.

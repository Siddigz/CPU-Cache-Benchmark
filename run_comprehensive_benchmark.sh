#!/bin/bash
# Comprehensive benchmark runner that generates many data points

OUTPUT_FILE="comprehensive_results.csv"

# Start with CSV header
echo "benchmark,parameter,size,iterations,time_ns" > "$OUTPUT_FILE"

echo "Running comprehensive benchmarks..."
echo "This will take a few minutes..."

# Sequential vs Random with different sizes
echo "Testing Sequential vs Random with different sizes..."
for size in 1024 4096 16384 65536 262144 1048576 4194304; do
    ./benchmark --benchmark sequential --size $size --iterations 1000 --format csv | tail -2 >> "$OUTPUT_FILE"
done

# Stride with different stride values
echo "Testing Stride with different stride values..."
for stride in 1 2 4 8 16 32 64 128 256; do
    ./benchmark --benchmark stride --stride $stride --size 1048576 --iterations 1000 --format csv | tail -1 >> "$OUTPUT_FILE"
done

# AoS vs SoA with different sizes
echo "Testing AoS vs SoA with different sizes..."
for size in 1024 4096 16384 65536 262144 1048576 4194304; do
    ./benchmark --benchmark aos-soa --size $size --iterations 1000 --format csv | tail -2 >> "$OUTPUT_FILE"
done

# Pointer Chasing with different sizes
echo "Testing Pointer Chasing with different sizes..."
for size in 1024 4096 16384 65536 262144 1048576 4194304; do
    ./benchmark --benchmark pointer-chasing --size $size --iterations 1000 --format csv | tail -1 >> "$OUTPUT_FILE"
done

echo "Done! Results saved to $OUTPUT_FILE"
echo "Run: python3 visualize.py $OUTPUT_FILE --benchmark all --output results.png"


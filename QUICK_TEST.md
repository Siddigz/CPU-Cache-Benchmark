# Quick Test Commands for Windows

## Step 1: Compile
```powershell
gcc -O2 -Wall -Wextra -std=c11 -o benchmark.exe benchmark.c
```

## Step 2: Quick Test - Single Benchmark
```powershell
.\benchmark.exe --benchmark sequential --size 1048576 --iterations 10000 --format csv
```

You should see output like:
```
benchmark,parameter,size,iterations,time_ns
sequential-vs-random,sequential,1048576,10000,0.523
sequential-vs-random,random,1048576,10000,12.345
```

## Step 3: Test All Benchmarks

**Windows CMD:**
```cmd
benchmark.exe --benchmark all --size 1048576 --iterations 10000 --format csv > test_results.csv
```

**Windows PowerShell:**
```powershell
.\benchmark.exe --benchmark all --size 1048576 --iterations 10000 --format csv | Out-File -Encoding utf8 test_results.csv
```

## Step 4: View Results

**Windows CMD:**
```cmd
type test_results.csv
```

**Windows PowerShell:**
```powershell
Get-Content test_results.csv
```

## Step 5: Test JSON Output
```powershell
.\benchmark.exe --benchmark stride --stride 16 --size 1048576 --iterations 10000 --format json
```

## Step 6: Test Visualization (Optional)
```powershell
pip install matplotlib numpy
python visualize.py test_results.csv --benchmark sequential
```

## Quick Test with Smaller Data (Faster)
```powershell
.\benchmark.exe --benchmark all --size 65536 --iterations 1000 --format csv
```


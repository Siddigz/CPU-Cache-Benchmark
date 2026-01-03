#!/usr/bin/env python3
"""
CPU Cache Benchmark Visualizer
Loads benchmark results from CSV or JSON and creates visualizations
"""

import json
import csv
import sys
import argparse
import matplotlib.pyplot as plt
import numpy as np
from pathlib import Path

# Typical cache sizes (L1, L2, L3) - adjust for your CPU
L1_CACHE_SIZE = 32 * 1024  # 32 KB
L2_CACHE_SIZE = 256 * 1024  # 256 KB
L3_CACHE_SIZE = 8 * 1024 * 1024  # 8 MB


def load_data(filename):
    """Load benchmark data from CSV or JSON file"""
    path = Path(filename)
    if not path.exists():
        print(f"Error: File {filename} not found", file=sys.stderr)
        return None
    
    if path.suffix.lower() == '.json':
        with open(path, 'r') as f:
            return json.load(f)
    else:
        # Assume CSV - try different encodings
        data = []
        encodings = ['utf-8-sig', 'utf-8', 'latin-1', 'cp1252']
        for encoding in encodings:
            try:
                with open(path, 'r', encoding=encoding, newline='') as f:
                    reader = csv.DictReader(f)
                    for row in reader:
                        data.append(row)
                return data
            except (UnicodeDecodeError, UnicodeError):
                continue
        # If all encodings fail, try with errors='replace'
        with open(path, 'r', encoding='utf-8', errors='replace', newline='') as f:
            reader = csv.DictReader(f)
            for row in reader:
                data.append(row)
        return data


def parse_csv_data(data):
    """Parse CSV data into structured format"""
    benchmarks = {
        'sequential-vs-random': {'sequential': [], 'random': []},
        'stride': [],
        'aos-soa': {'aos': [], 'soa': []},
        'pointer-chasing': []
    }
    
    for row in data:
        bench_type = row.get('benchmark', '').strip()
        if bench_type == 'sequential-vs-random':
            pattern = row.get('parameter', '').strip()
            if pattern and row.get('time_ns'):
                benchmarks[bench_type][pattern].append({
                    'size': int(row['size']),
                    'time_ns': float(row['time_ns'])
                })
        elif bench_type == 'stride':
            if row.get('time_ns'):
                benchmarks[bench_type].append({
                    'stride': int(row['parameter']),
                    'size': int(row['size']),
                    'time_ns': float(row['time_ns'])
                })
        elif bench_type == 'aos-soa':
            layout = row.get('parameter', '').strip()
            if layout and row.get('time_ns'):
                benchmarks[bench_type][layout].append({
                    'size': int(row['size']),
                    'time_ns': float(row['time_ns'])
                })
        elif bench_type == 'pointer-chasing':
            if row.get('time_ns'):
                benchmarks[bench_type].append({
                    'size': int(row['size']),
                    'time_ns': float(row['time_ns'])
                })
    
    return benchmarks


def parse_json_data(data):
    """Parse JSON data into structured format"""
    benchmarks = {
        'sequential-vs-random': {'sequential': [], 'random': []},
        'stride': [],
        'aos-soa': {'aos': [], 'soa': []},
        'pointer-chasing': []
    }
    
    for bench in data.get('benchmarks', []):
        bench_type = bench.get('type', '')
        if bench_type == 'sequential-vs-random':
            for result in bench.get('results', []):
                pattern = result['pattern']
                benchmarks[bench_type][pattern].append({
                    'size': bench['array_size'],
                    'time_ns': result['time_ns']
                })
        elif bench_type == 'stride':
            benchmarks[bench_type].append({
                'stride': bench['stride'],
                'size': bench['array_size'],
                'time_ns': bench['time_ns']
            })
        elif bench_type == 'aos-soa':
            for result in bench.get('results', []):
                layout = result['layout']
                benchmarks[bench_type][layout].append({
                    'size': bench['count'] * 12,  # 3 ints = 12 bytes
                    'time_ns': result['time_ns']
                })
        elif bench_type == 'pointer-chasing':
            benchmarks[bench_type].append({
                'size': bench['count'] * 16,  # Node structure size
                'time_ns': bench['time_ns']
            })
    
    return benchmarks


def calculate_stats(data):
    """Calculate mean, min, max, and standard deviation"""
    if not data:
        return None
    return {
        'mean': np.mean(data),
        'min': np.min(data),
        'max': np.max(data),
        'std': np.std(data)
    }


def save_stats_file(filename, title, stats_dict, analysis=None):
    """Save statistics to a text file"""
    try:
        with open(filename, 'w') as f:
            f.write(f"{title}\n")
            f.write("=" * len(title) + "\n\n")
            
            f.write("Statistics:\n")
            f.write("-" * 20 + "\n")
            
            for series_name, stats in stats_dict.items():
                if stats:
                    f.write(f"\n{series_name}:\n")
                    f.write(f"  Mean: {stats['mean']:.4f} ns\n")
                    f.write(f"  Min:  {stats['min']:.4f} ns\n")
                    f.write(f"  Max:  {stats['max']:.4f} ns\n")
                    f.write(f"  Std:  {stats['std']:.4f} ns\n")
            
            if analysis:
                f.write("\nAnalysis:\n")
                f.write("-" * 20 + "\n")
                f.write(analysis + "\n")
            
        print(f"Saved statistics to {filename}")
    except Exception as e:
        print(f"Error saving statistics to {filename}: {e}", file=sys.stderr)


def plot_sequential_random(benchmarks, output_file=None):
    """Plot sequential vs random access comparison"""
    seq_data = benchmarks['sequential-vs-random']['sequential']
    rand_data = benchmarks['sequential-vs-random']['random']
    
    if not seq_data or not rand_data:
        print("Warning: No sequential vs random data to plot")
        return
    
    sizes = [d['size'] for d in seq_data]
    seq_times = [d['time_ns'] for d in seq_data]
    rand_times = [d['time_ns'] for d in rand_data]
    
    fig, ax = plt.subplots(figsize=(10, 6))
    ax.plot(sizes, seq_times, 'o-', label='Sequential', linewidth=2, markersize=6)
    ax.plot(sizes, rand_times, 's-', label='Random', linewidth=2, markersize=6)
    
    ax.set_xlabel('Array Size (bytes)', fontsize=12)
    ax.set_ylabel('Access Time (ns)', fontsize=12)
    ax.set_title('Sequential vs Random Access Performance', fontsize=14, fontweight='bold')
    ax.legend(fontsize=11)
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    # Add cache size annotations
    for cache_size, label in [(L1_CACHE_SIZE, 'L1'), (L2_CACHE_SIZE, 'L2'), (L3_CACHE_SIZE, 'L3')]:
        if cache_size <= max(sizes):
            ax.axvline(x=cache_size, color='red', linestyle='--', alpha=0.5, linewidth=1)
            ax.text(cache_size, ax.get_ylim()[1] * 0.9, label, rotation=90, va='top', fontsize=9)
    
    plt.tight_layout()
    
    # Save statistics
    txt_filename = "results_sequential.txt"
    if output_file:
        txt_filename = str(Path(output_file).with_suffix('.txt'))
        
    stats = {
        'Sequential Access': calculate_stats(seq_times),
        'Random Access': calculate_stats(rand_times)
    }
    
    save_stats_file(txt_filename, "Sequential vs Random Access Analysis", stats)

    if output_file:
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        print(f"Saved plot to {output_file}")
    else:
        plt.show()


def plot_stride(benchmarks, output_file=None):
    """Plot stride access performance"""
    stride_data = benchmarks['stride']
    
    if not stride_data:
        print("Warning: No stride data to plot")
        return
    
    strides = sorted(set(d['stride'] for d in stride_data))
    times_by_stride = {s: [] for s in strides}
    
    for d in stride_data:
        times_by_stride[d['stride']].append(d['time_ns'])
    
    avg_times = [np.mean(times_by_stride[s]) for s in strides]
    
    fig, ax = plt.subplots(figsize=(10, 6))
    ax.plot(strides, avg_times, 'o-', linewidth=2, markersize=8, color='purple')
    
    ax.set_xlabel('Stride', fontsize=12)
    ax.set_ylabel('Access Time (ns)', fontsize=12)
    ax.set_title('Stride Access Performance', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    plt.tight_layout()
    
    # Save statistics
    txt_filename = "results_stride.txt"
    if output_file:
        txt_filename = str(Path(output_file).with_suffix('.txt'))
        
    stats = {
        'Stride Access': calculate_stats(avg_times)
    }
    
    save_stats_file(txt_filename, "Stride Access Analysis", stats)
    
    if output_file:
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        print(f"Saved plot to {output_file}")
    else:
        plt.show()


def plot_aos_soa(benchmarks, output_file=None):
    """Plot Array of Structs vs Struct of Arrays comparison"""
    aos_data = benchmarks['aos-soa']['aos']
    soa_data = benchmarks['aos-soa']['soa']
    
    if not aos_data or not soa_data:
        print("Warning: No AoS vs SoA data to plot")
        return
    
    # Use sizes from one of them (should be same)
    sizes = [d['size'] for d in aos_data]
    aos_times = [d['time_ns'] for d in aos_data]
    soa_times = [d['time_ns'] for d in soa_data]
    
    x = np.arange(len(sizes))
    width = 0.35
    
    fig, ax = plt.subplots(figsize=(10, 6))
    bars1 = ax.bar(x - width/2, aos_times, width, label='Array of Structs', alpha=0.8)
    bars2 = ax.bar(x + width/2, soa_times, width, label='Struct of Arrays', alpha=0.8)
    
    ax.set_xlabel('Data Size (bytes)', fontsize=12)
    ax.set_ylabel('Access Time (ns)', fontsize=12)
    ax.set_title('Array of Structs vs Struct of Arrays Performance', fontsize=14, fontweight='bold')
    ax.set_xticks(x)
    ax.set_xticklabels([f'{s//1024}KB' if s < 1024*1024 else f'{s//(1024*1024)}MB' for s in sizes], rotation=45, ha='right')
    ax.legend(fontsize=11)
    ax.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    
    # Save statistics
    txt_filename = "results_aos_soa.txt"
    if output_file:
        txt_filename = str(Path(output_file).with_suffix('.txt'))
        
    stats = {
        'Array of Structs (AoS)': calculate_stats(aos_times),
        'Struct of Arrays (SoA)': calculate_stats(soa_times)
    }
    
    save_stats_file(txt_filename, "AoS vs SoA Analysis", stats)
    
    if output_file:
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        print(f"Saved plot to {output_file}")
    else:
        plt.show()


def plot_pointer_chasing(benchmarks, output_file=None):
    """Plot pointer chasing performance"""
    pc_data = benchmarks['pointer-chasing']
    
    if not pc_data:
        print("Warning: No pointer chasing data to plot")
        return
    
    sizes = [d['size'] for d in pc_data]
    times = [d['time_ns'] for d in pc_data]
    
    fig, ax = plt.subplots(figsize=(10, 6))
    ax.plot(sizes, times, 'o-', linewidth=2, markersize=8, color='orange')
    
    ax.set_xlabel('Data Size (bytes)', fontsize=12)
    ax.set_ylabel('Access Time per Pointer Dereference (ns)', fontsize=12)
    ax.set_title('Pointer Chasing Performance', fontsize=14, fontweight='bold')
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    # Add cache size annotations
    for cache_size, label in [(L1_CACHE_SIZE, 'L1'), (L2_CACHE_SIZE, 'L2'), (L3_CACHE_SIZE, 'L3')]:
        if cache_size <= max(sizes):
            ax.axvline(x=cache_size, color='red', linestyle='--', alpha=0.5, linewidth=1)
            ax.text(cache_size, ax.get_ylim()[1] * 0.9, label, rotation=90, va='top', fontsize=9)
    
    plt.tight_layout()
    
    # Save statistics
    txt_filename = "results_pointer_chasing.txt"
    if output_file:
        txt_filename = str(Path(output_file).with_suffix('.txt'))
        
    stats = {
        'Pointer Chasing': calculate_stats(times)
    }
    
    save_stats_file(txt_filename, "Pointer Chasing Analysis", stats)
    
    if output_file:
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        print(f"Saved plot to {output_file}")
    else:
        plt.show()


def main():
    parser = argparse.ArgumentParser(description='Visualize CPU cache benchmark results')
    parser.add_argument('input_file', help='Input CSV or JSON file with benchmark results')
    parser.add_argument('--benchmark', choices=['sequential', 'stride', 'aos-soa', 'pointer-chasing', 'all'],
                       default='all', help='Which benchmark to visualize (default: all)')
    parser.add_argument('--output', help='Output file for plot (default: display interactively)')
    
    args = parser.parse_args()
    
    # Load data
    data = load_data(args.input_file)
    if data is None:
        return 1
    
    # Parse data
    if isinstance(data, dict) and 'benchmarks' in data:
        benchmarks = parse_json_data(data)
    else:
        benchmarks = parse_csv_data(data)
    
    # Create visualizations
    benchmark = args.benchmark
    
    if benchmark == 'sequential' or benchmark == 'all':
        output = f"{args.output}_sequential.png" if args.output and benchmark == 'all' else args.output
        plot_sequential_random(benchmarks, output)
    
    if benchmark == 'stride' or benchmark == 'all':
        output = f"{args.output}_stride.png" if args.output and benchmark == 'all' else args.output
        plot_stride(benchmarks, output)
    
    if benchmark == 'aos-soa' or benchmark == 'all':
        output = f"{args.output}_aos_soa.png" if args.output and benchmark == 'all' else args.output
        plot_aos_soa(benchmarks, output)
    
    if benchmark == 'pointer-chasing' or benchmark == 'all':
        output = f"{args.output}_pointer_chasing.png" if args.output and benchmark == 'all' else args.output
        plot_pointer_chasing(benchmarks, output)
    
    return 0


if __name__ == '__main__':
    sys.exit(main())


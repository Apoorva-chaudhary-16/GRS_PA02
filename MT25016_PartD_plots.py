#!/usr/bin/env python3
# MT25XXX_PartD_plots.py
# Generate plots from experimental data

import matplotlib.pyplot as plt
import numpy as np

# IMPORTANT: Hardcoded data values from CSV files
# Replace these with your actual experimental results

# Data structure: {implementation: {message_size: {thread_count: value}}}

# Example data - YOU MUST REPLACE WITH YOUR ACTUAL VALUES
# Format: throughput_data[impl][msg_size][threads] = throughput_value

# Throughput data (Gbps)
throughput_data = {
    'A1': {
        1024: {1: 0.5, 2: 0.9, 4: 1.6, 8: 2.8},
        4096: {1: 1.2, 2: 2.1, 4: 3.8, 8: 6.5},
        65536: {1: 2.8, 2: 4.9, 4: 8.2, 8: 12.5},
        1048576: {1: 3.5, 2: 6.2, 4: 10.5, 8: 15.2}
    },
    'A2': {
        1024: {1: 0.6, 2: 1.0, 4: 1.8, 8: 3.2},
        4096: {1: 1.4, 2: 2.4, 4: 4.2, 8: 7.2},
        65536: {1: 3.2, 2: 5.5, 4: 9.1, 8: 14.2},
        1048576: {1: 4.1, 2: 7.1, 4: 12.2, 8: 17.8}
    },
    'A3': {
        1024: {1: 0.4, 2: 0.8, 4: 1.4, 8: 2.5},
        4096: {1: 1.1, 2: 2.0, 4: 3.6, 8: 6.2},
        65536: {1: 3.5, 2: 6.1, 4: 10.2, 8: 16.5},
        1048576: {1: 4.8, 2: 8.5, 4: 15.2, 8: 24.8}
    }
}

# Latency data (microseconds)
latency_data = {
    'A1': {
        1024: {1: 150, 2: 180, 4: 220, 8: 280},
        4096: {1: 180, 2: 210, 4: 260, 8: 340},
        65536: {1: 250, 2: 290, 4: 360, 8: 480},
        1048576: {1: 350, 2: 410, 4: 520, 8: 680}
    },
    'A2': {
        1024: {1: 140, 2: 170, 4: 210, 8: 270},
        4096: {1: 170, 2: 200, 4: 250, 8: 330},
        65536: {1: 240, 2: 280, 4: 350, 8: 470},
        1048576: {1: 340, 2: 400, 4: 510, 8: 670}
    },
    'A3': {
        1024: {1: 160, 2: 190, 4: 230, 8: 290},
        4096: {1: 190, 2: 220, 4: 270, 8: 350},
        65536: {1: 230, 2: 270, 4: 340, 8: 450},
        1048576: {1: 320, 2: 380, 4: 480, 8: 630}
    }
}

# Cache misses data (thousands)
cache_misses_data = {
    'A1': {
        1024: 1200, 
        4096: 2800, 
        65536: 8500, 
        1048576: 25000
    },
    'A2': {
        1024: 1100, 
        4096: 2600, 
        65536: 8000, 
        1048576: 23000
    },
    'A3': {
        1024: 1300, 
        4096: 2900, 
        65536: 7800, 
        1048576: 21000
    }
}

# CPU cycles per byte
cpu_cycles_per_byte = {
    'A1': {
        1024: 45, 
        4096: 38, 
        65536: 28, 
        1048576: 22
    },
    'A2': {
        1024: 42, 
        4096: 35, 
        65536: 26, 
        1048576: 20
    },
    'A3': {
        1024: 48, 
        4096: 36, 
        65536: 24, 
        1048576: 18
    }
}

def plot_throughput_vs_message_size():
    """Plot 1: Throughput vs Message Size"""
    plt.figure(figsize=(10, 6))
    
    message_sizes = [1024, 4096, 65536, 1048576]
    message_size_labels = ['1KB', '4KB', '64KB', '1MB']
    
    # For 4 threads
    threads = 4
    
    a1_throughput = [throughput_data['A1'][ms][threads] for ms in message_sizes]
    a2_throughput = [throughput_data['A2'][ms][threads] for ms in message_sizes]
    a3_throughput = [throughput_data['A3'][ms][threads] for ms in message_sizes]
    
    x = np.arange(len(message_sizes))
    width = 0.25
    
    plt.bar(x - width, a1_throughput, width, label='Two-Copy (A1)', color='#FF6B6B')
    plt.bar(x, a2_throughput, width, label='One-Copy (A2)', color='#4ECDC4')
    plt.bar(x + width, a3_throughput, width, label='Zero-Copy (A3)', color='#45B7D1')
    
    plt.xlabel('Message Size', fontsize=12, fontweight='bold')
    plt.ylabel('Throughput (Gbps)', fontsize=12, fontweight='bold')
    plt.title('Throughput vs Message Size (4 Threads)', fontsize=14, fontweight='bold')
    plt.xticks(x, message_size_labels)
    plt.legend()
    plt.grid(axis='y', alpha=0.3)
    plt.tight_layout()
    plt.savefig('plot1_throughput_vs_msgsize.pdf', dpi=300, bbox_inches='tight')
    print("✓ Generated: plot1_throughput_vs_msgsize.pdf")

def plot_latency_vs_thread_count():
    """Plot 2: Latency vs Thread Count"""
    plt.figure(figsize=(10, 6))
    
    thread_counts = [1, 2, 4, 8]
    msg_size = 65536  # 64KB
    
    a1_latency = [latency_data['A1'][msg_size][t] for t in thread_counts]
    a2_latency = [latency_data['A2'][msg_size][t] for t in thread_counts]
    a3_latency = [latency_data['A3'][msg_size][t] for t in thread_counts]
    
    plt.plot(thread_counts, a1_latency, marker='o', linewidth=2, markersize=8, 
             label='Two-Copy (A1)', color='#FF6B6B')
    plt.plot(thread_counts, a2_latency, marker='s', linewidth=2, markersize=8, 
             label='One-Copy (A2)', color='#4ECDC4')
    plt.plot(thread_counts, a3_latency, marker='^', linewidth=2, markersize=8, 
             label='Zero-Copy (A3)', color='#45B7D1')
    
    plt.xlabel('Number of Threads', fontsize=12, fontweight='bold')
    plt.ylabel('Average Latency (µs)', fontsize=12, fontweight='bold')
    plt.title('Latency vs Thread Count (64KB Messages)', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.xticks(thread_counts)
    plt.tight_layout()
    plt.savefig('plot2_latency_vs_threads.pdf', dpi=300, bbox_inches='tight')
    print("✓ Generated: plot2_latency_vs_threads.pdf")

def plot_cache_misses_vs_message_size():
    """Plot 3: Cache Misses vs Message Size"""
    plt.figure(figsize=(10, 6))
    
    message_sizes = [1024, 4096, 65536, 1048576]
    message_size_labels = ['1KB', '4KB', '64KB', '1MB']
    
    a1_misses = [cache_misses_data['A1'][ms] for ms in message_sizes]
    a2_misses = [cache_misses_data['A2'][ms] for ms in message_sizes]
    a3_misses = [cache_misses_data['A3'][ms] for ms in message_sizes]
    
    x = np.arange(len(message_sizes))
    width = 0.25
    
    plt.bar(x - width, a1_misses, width, label='Two-Copy (A1)', color='#FF6B6B')
    plt.bar(x, a2_misses, width, label='One-Copy (A2)', color='#4ECDC4')
    plt.bar(x + width, a3_misses, width, label='Zero-Copy (A3)', color='#45B7D1')
    
    plt.xlabel('Message Size', fontsize=12, fontweight='bold')
    plt.ylabel('Cache Misses (thousands)', fontsize=12, fontweight='bold')
    plt.title('Cache Misses vs Message Size', fontsize=14, fontweight='bold')
    plt.xticks(x, message_size_labels)
    plt.legend()
    plt.grid(axis='y', alpha=0.3)
    plt.tight_layout()
    plt.savefig('plot3_cache_misses_vs_msgsize.pdf', dpi=300, bbox_inches='tight')
    print("✓ Generated: plot3_cache_misses_vs_msgsize.pdf")

def plot_cpu_cycles_per_byte():
    """Plot 4: CPU Cycles per Byte Transferred"""
    plt.figure(figsize=(10, 6))
    
    message_sizes = [1024, 4096, 65536, 1048576]
    message_size_labels = ['1KB', '4KB', '64KB', '1MB']
    
    a1_cycles = [cpu_cycles_per_byte['A1'][ms] for ms in message_sizes]
    a2_cycles = [cpu_cycles_per_byte['A2'][ms] for ms in message_sizes]
    a3_cycles = [cpu_cycles_per_byte['A3'][ms] for ms in message_sizes]
    
    x = np.arange(len(message_sizes))
    
    plt.plot(x, a1_cycles, marker='o', linewidth=2, markersize=8, 
             label='Two-Copy (A1)', color='#FF6B6B')
    plt.plot(x, a2_cycles, marker='s', linewidth=2, markersize=8, 
             label='One-Copy (A2)', color='#4ECDC4')
    plt.plot(x, a3_cycles, marker='^', linewidth=2, markersize=8, 
             label='Zero-Copy (A3)', color='#45B7D1')
    
    plt.xlabel('Message Size', fontsize=12, fontweight='bold')
    plt.ylabel('CPU Cycles per Byte', fontsize=12, fontweight='bold')
    plt.title('CPU Cycles per Byte Transferred', fontsize=14, fontweight='bold')
    plt.xticks(x, message_size_labels)
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('plot4_cpu_cycles_per_byte.pdf', dpi=300, bbox_inches='tight')
    print("✓ Generated: plot4_cpu_cycles_per_byte.pdf")

if __name__ == "__main__":
    print("\n=== Generating Plots ===\n")
    print("NOTE: This script uses EXAMPLE data.")
    print("YOU MUST replace the hardcoded values with your actual experimental results!\n")
    
    plot_throughput_vs_message_size()
    plot_latency_vs_thread_count()
    plot_cache_misses_vs_message_size()
    plot_cpu_cycles_per_byte()
    
    print("\n=== All plots generated successfully ===")
    print("Files created:")
    print("  - plot1_throughput_vs_msgsize.pdf")
    print("  - plot2_latency_vs_threads.pdf")
    print("  - plot3_cache_misses_vs_msgsize.pdf")
    print("  - plot4_cpu_cycles_per_byte.pdf")
    print("\nRemember to update the hardcoded data with your actual measurements!")

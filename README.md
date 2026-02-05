# MT25XXX - Replace XXX with your roll number
# PA02: Analysis of Network I/O Primitives using "perf" tool

## Project Overview
This project implements and compares three socket communication approaches:
- **Part A1**: Two-Copy (send/recv)
- **Part A2**: One-Copy (sendmsg with iovec)
- **Part A3**: Zero-Copy (sendmsg with MSG_ZEROCOPY)

## Prerequisites
- Linux environment (Ubuntu 20.04+ recommended)
- GCC compiler
- pthread library
- perf tool
- Python 3 with matplotlib (for plotting)

## Directory Structure
```
MT25XXX_PA02/
├── common.h                        # Shared definitions
├── serialization.c                 # Serialization functions
├── MT25XXX_PartA1_Server.c        # Two-copy server
├── MT25XXX_PartA1_Client.c        # Two-copy client
├── MT25XXX_PartA2_Server.c        # One-copy server
├── MT25XXX_PartA2_Client.c        # One-copy client
├── MT25XXX_PartA3_Server.c        # Zero-copy server
├── MT25XXX_PartA3_Client.c        # Zero-copy client
├── Makefile                        # Build system
├── MT25XXX_PartC_experiment.sh    # Automation script
├── MT25XXX_PartD_plots.py         # Plotting script
└── README.md                       # This file
```

## Building the Project

### Compile all implementations:
```bash
make
```

### Compile specific implementation:
```bash
make a1  # Two-copy only
make a2  # One-copy only
make a3  # Zero-copy only
```

### Clean build artifacts:
```bash
make clean
```

## Setting Up Network Namespaces

The assignment requires running client and server in separate network namespaces.

### Create namespaces and veth pair:
```bash
# Create server namespace
sudo ip netns add server_ns

# Create client namespace
sudo ip netns add client_ns

# Create veth pair
sudo ip link add veth0 type veth peer name veth1

# Move veth1 to server namespace
sudo ip link set veth1 netns server_ns

# Move veth0 to client namespace  
sudo ip link set veth0 netns client_ns

# Configure server namespace
sudo ip netns exec server_ns ip addr add 192.168.1.2/24 dev veth1
sudo ip netns exec server_ns ip link set veth1 up
sudo ip netns exec server_ns ip link set lo up

# Configure client namespace
sudo ip netns exec client_ns ip addr add 192.168.1.1/24 dev veth0
sudo ip netns exec client_ns ip link set veth0 up
sudo ip netns exec client_ns ip link set lo up
```

### Verify setup:
```bash
# Ping from client to server
sudo ip netns exec client_ns ping -c 3 192.168.1.2
```

## Running Experiments

### Manual Testing

#### Terminal 1 (Server):
```bash
# Part A1
sudo ip netns exec server_ns ./MT25XXX_PartA1_Server 8080 1024

# Part A2
sudo ip netns exec server_ns ./MT25XXX_PartA2_Server 8080 1024

# Part A3
sudo ip netns exec server_ns ./MT25XXX_PartA3_Server 8080 1024
```

#### Terminal 2 (Client):
```bash
# Part A1
sudo ip netns exec client_ns ./MT25XXX_PartA1_Client 192.168.1.2 8080 10 4

# Part A2
sudo ip netns exec client_ns ./MT25XXX_PartA2_Client 192.168.1.2 8080 10 4

# Part A3
sudo ip netns exec client_ns ./MT25XXX_PartA3_Client 192.168.1.2 8080 10 4
```

Parameters:
- `8080`: Port number
- `1024`: Message size (bytes)
- `10`: Duration (seconds)
- `4`: Number of threads

### Automated Experiments
```bash
chmod +x MT25016_PartC_experiment.sh
sudo ./MT25016_PartC_experiment.sh
```

This will:
1. Compile all implementations
2. Run experiments with different message sizes and thread counts
3. Collect perf statistics
4. Generate CSV files in `./results/` directory

## Generating Plots

1. Update `MT25XXX_PartD_plots.py` with your actual experimental data
2. Run the plotting script:
```bash
python3 MT25XXX_PartD_plots.py
```

This generates 4 PDF plots:
- plot1_throughput_vs_msgsize.pdf
- plot2_latency_vs_threads.pdf
- plot3_cache_misses_vs_msgsize.pdf
- plot4_cpu_cycles_per_byte.pdf

## Cleanup

### Remove namespaces:
```bash
sudo ip netns del server_ns
sudo ip netns del client_ns
```

## Troubleshooting

### Issue: "perf not found"
Solution: Install perf for your kernel version
```bash
sudo apt install linux-tools-generic linux-tools-$(uname -r)
```

### Issue: "Permission denied" for network namespaces
Solution: All namespace commands require sudo

### Issue: MSG_ZEROCOPY not supported
Solution: Requires Linux kernel 4.14+. Check with:
```bash
uname -r
```

### Issue: Connection refused
Solution: Verify:
1. Server is running
2. Correct IP address (192.168.1.2 for server)
3. Namespaces are configured properly

## Understanding the Implementations

### Two-Copy (A1):
Uses standard send()/recv()
- Copy 1: User space → Kernel space
- Copy 2: Kernel space → NIC

### One-Copy (A2):
Uses sendmsg() with iovec
- Eliminates user→kernel copy
- Only: User space → NIC (via DMA)

### Zero-Copy (A3):
Uses sendmsg() with MSG_ZEROCOPY
- Pages pinned in memory
- NIC reads directly via DMA
- No copies!

## Notes
- Replace MT25XXX with your actual roll number in all file names
- All measurements should be done in the college lab with native Linux
- Update the plotting script with your actual experimental data
- Document all AI usage in your report as per assignment requirements

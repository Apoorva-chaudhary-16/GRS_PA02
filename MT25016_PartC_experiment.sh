#!/bin/bash
# MT25016_PartC_experiment.sh - ULTRA-ROBUST VERSION
# Server-Side Profiling with Multiple Output Parsing Strategies

# --- Configuration ---
PORT=8080
DURATION=10
SERVER_IP="192.168.1.2"
CLIENT_IP="192.168.1.1"
RESULTS_DIR="results"
mkdir -p $RESULTS_DIR

# --- Parameters ---
MESSAGE_SIZES=(1024 4096 65536 1048576 4194304 16777216)  # 1KB, 4KB, 64KB, 1MB, 4MB
THREAD_COUNTS=(1 2 4 8)

# --- Namespace Setup ---
setup_namespaces() {
    echo "=== Setting up Network Namespaces ==="
   
    if ip netns list | grep -q "server_ns"; then
        echo "Cleaning up existing namespaces..."
        sudo ip netns del server_ns 2>/dev/null
        sudo ip netns del client_ns 2>/dev/null
        sleep 1
    fi
   
    sudo ip netns add server_ns
    sudo ip netns add client_ns
    sudo ip link add veth0 type veth peer name veth1
    sudo ip link set veth1 netns server_ns
    sudo ip link set veth0 netns client_ns
    sudo ip netns exec server_ns ip addr add ${SERVER_IP}/24 dev veth1
    sudo ip netns exec server_ns ip link set veth1 up
    sudo ip netns exec server_ns ip link set lo up
    sudo ip netns exec client_ns ip addr add ${CLIENT_IP}/24 dev veth0
    sudo ip netns exec client_ns ip link set veth0 up
    sudo ip netns exec client_ns ip link set lo up
   
    echo "Verifying connectivity..."
    if sudo ip netns exec client_ns ping -c 2 -W 1 ${SERVER_IP} > /dev/null 2>&1; then
        echo "✓ Namespaces configured successfully!"
    else
        echo "✗ Connectivity test failed!"
        exit 1
    fi
    echo ""
}

cleanup_namespaces() {
    sudo ip netns del server_ns 2>/dev/null
    sudo ip netns del client_ns 2>/dev/null
}

# --- CPU Event Detection ---
detect_cpu_events() {
    echo "=== Detecting CPU Architecture ==="
    if perf list 2>/dev/null | grep -q "cpu_core"; then
        echo "✓ Hybrid CPU detected"
        E_CYCLES="cpu_core/cycles/"
        E_L1_MISS="cpu_core/L1-dcache-load-misses/"
        E_LLC_MISS="cpu_core/LLC-load-misses/"
    else
        echo "✓ Standard CPU detected"
        E_CYCLES="cycles"
        E_L1_MISS="L1-dcache-load-misses"
        E_LLC_MISS="LLC-load-misses"
    fi
    E_CS="context-switches"
    PERF_EVENTS="$E_CYCLES,$E_L1_MISS,$E_LLC_MISS,$E_CS"
    echo "  Events: $PERF_EVENTS"
    echo ""
}

# --- ROBUST OUTPUT PARSING FUNCTION ---
extract_metric() {
    local file=$1
    local metric_name=$2
    local result=""
   
    case "$metric_name" in
        "throughput")
            # Try multiple methods to extract throughput
            # Method 1: Direct grep for "Throughput: X.XXX Gbps"
            result=$(grep "Throughput:" "$file" 2>/dev/null | awk '{print $2}')
           
            # Method 2: Regex extraction if method 1 fails
            if [ -z "$result" ]; then
                result=$(grep -i "throughput" "$file" 2>/dev/null | grep -oP '\d+\.\d+' | head -1)
            fi
           
            # Method 3: Search for any decimal number near "Gbps"
            if [ -z "$result" ]; then
                result=$(grep -i "gbps" "$file" 2>/dev/null | grep -oP '\d+\.\d+' | head -1)
            fi
            ;;
           
        "latency")
            # Try multiple methods to extract latency
            # Method 1: Direct grep for "Average latency: X.XX"
            result=$(grep "Average latency:" "$file" 2>/dev/null | awk '{print $3}')
           
            # Method 2: Regex extraction if method 1 fails
            if [ -z "$result" ]; then
                result=$(grep -i "latency" "$file" 2>/dev/null | grep -oP '\d+\.\d+' | head -1)
            fi
           
            # Method 3: Look for "latency:" and extract number
            if [ -z "$result" ]; then
                result=$(grep -i "latency:" "$file" 2>/dev/null | grep -oP '\d+\.\d+' | tail -1)
            fi
            ;;
    esac
   
    # Remove any non-numeric characters except decimal point
    result=$(echo "$result" | tr -cd '0-9.')
   
    # Return result or 0.0 if empty
    if [ -z "$result" ]; then
        echo "0.0"
    else
        echo "$result"
    fi
}

# --- Main Experiment Function ---
run_experiment() {
    local impl=$1
    local size=$2
    local threads=$3
    local csv_file=$4
   
    echo "[$((experiment_count))/48] Part${impl}: ${size}B, ${threads} threads"
   
    local server_bin="./MT25016_Part${impl}_Server"
    local client_bin="./MT25016_Part${impl}_Client"
    local perf_temp="${RESULTS_DIR}/perf_${impl}_${size}_${threads}.txt"
    local client_temp="${RESULTS_DIR}/client_${impl}_${size}_${threads}.txt"
    local server_log="${RESULTS_DIR}/server_${impl}_${size}_${threads}.log"
   
    # Start SERVER with perf profiling
    sudo ip netns exec server_ns perf stat \
        -e "$PERF_EVENTS" \
        -x, -o "$perf_temp" \
        $server_bin $PORT $size > "$server_log" 2>&1 &
   
    local server_pid=$!
    sleep 2
   
    # Run CLIENT and capture output
    sudo ip netns exec client_ns $client_bin $SERVER_IP $PORT $DURATION $threads > "$client_temp" 2>&1
   
    # Stop server gracefully
    sleep 1
    sudo kill -SIGINT $server_pid 2>/dev/null
    sleep 2
   
    # Force kill if needed
    if kill -0 $server_pid 2>/dev/null; then
        sudo kill -9 $server_pid 2>/dev/null
        sleep 1
    fi
   
    # Parse client metrics using robust function
    local tput=$(extract_metric "$client_temp" "throughput")
    local lat=$(extract_metric "$client_temp" "latency")
   
    # Debug output if parsing failed
    if [ "$tput" == "0.0" ] || [ "$lat" == "0.0" ]; then
        echo "  ⚠ Warning: Parsing failed. Client output:"
        echo "  ----------------------------------------"
        tail -15 "$client_temp" | sed 's/^/  | /'
        echo "  ----------------------------------------"
    fi
   
    # Parse perf metrics
    get_perf_val() {
        grep "$1" "$perf_temp" 2>/dev/null | head -1 | awk -F',' '{print $1}' | tr -cd '0-9'
    }
   
    local cpu_cycles=$(get_perf_val "cycles")
    local l1_misses=$(get_perf_val "L1-dcache-load-misses")
    local llc_misses=$(get_perf_val "LLC-load-misses")
    local ctx_switches=$(get_perf_val "context-switches")
   
    # Ensure numeric values
    [ -z "$cpu_cycles" ] && cpu_cycles="0"
    [ -z "$l1_misses" ] && l1_misses="0"
    [ -z "$llc_misses" ] && llc_misses="0"
    [ -z "$ctx_switches" ] && ctx_switches="0"
   
    # Write to CSV
    echo "$impl,$size,$threads,$tput,$lat,$cpu_cycles,$l1_misses,$llc_misses,$ctx_switches" >> $csv_file
   
    # Display summary
    echo "  Throughput: ${tput} Gbps | Latency: ${lat} µs"
    echo "  CPU: ${cpu_cycles} cycles | L1: ${l1_misses} | LLC: ${llc_misses} | CTX: ${ctx_switches}"
   
    # Keep temp files for debugging (remove after verification)
    # rm -f "$perf_temp" "$client_temp" "$server_log"
}

# --- Main Execution ---
echo "=========================================="
echo " PA02 Experiment - Server-Side Profiling"
echo "=========================================="

if [ "$EUID" -ne 0 ]; then
    echo "ERROR: Run with sudo"
    exit 1
fi

setup_namespaces
detect_cpu_events

echo "=== Compiling ==="
if make clean > /dev/null 2>&1 && make > /dev/null 2>&1; then
    echo "✓ Compilation successful"
else
    echo "✗ Compilation failed"
    cleanup_namespaces
    exit 1
fi
echo ""

# Initialize CSVs
HEADER="Implementation,MessageSize,Threads,Throughput_Gbps,Latency_us,CPUCycles,L1Misses,LLCMisses,ContextSwitches"
for impl in A1 A2 A3; do
    echo "$HEADER" > "${RESULTS_DIR}/MT25016_Part${impl}_results.csv"
done

# Run experiments
echo "=== Running 48 Experiments ==="
experiment_count=1

for impl in A1 A2 A3; do
    CSV="${RESULTS_DIR}/MT25016_Part${impl}_results.csv"
    for size in "${MESSAGE_SIZES[@]}"; do
        for threads in "${THREAD_COUNTS[@]}"; do
            run_experiment $impl $size $threads $CSV
            experiment_count=$((experiment_count + 1))
        done
    done
done

echo ""
echo "=========================================="
echo " Experiments Complete!"
echo "=========================================="
echo ""
echo "Results:"
for impl in A1 A2 A3; do
    lines=$(wc -l < "${RESULTS_DIR}/MT25016_Part${impl}_results.csv")
    echo "  MT25016_Part${impl}_results.csv: $lines lines"
done
echo ""

echo "Sample from PartA1:"
head -5 "${RESULTS_DIR}/MT25016_PartA1_results.csv"
echo ""

# Cleanup prompt
read -p "Cleanup namespaces? (y/N): " -n 1 -r
echo ""
if [[ $REPLY =~ ^[Yy]$ ]]; then
    cleanup_namespaces
    echo "✓ Cleaned up"
fi

echo ""
echo "Temp files saved in ${RESULTS_DIR}/ for debugging"
echo "To view client output: cat ${RESULTS_DIR}/client_A1_1024_1.txt"
echo "To view perf output: cat ${RESULTS_DIR}/perf_A1_1024_1.txt"
echo ""

exit 0

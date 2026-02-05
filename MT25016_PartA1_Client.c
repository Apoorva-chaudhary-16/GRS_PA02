// MT25XXX_PartA1_Client.c
// Two-Copy Implementation using send()/recv()

#include "MT25016_common.h"

// Global variables for statistics
pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
uint64_t total_bytes_received = 0;
uint64_t total_messages_received = 0;
struct timespec start_time, end_time;
int keep_running = 1;

/**
 * receiver_thread - Thread function to receive data from server
 * @arg: Pointer to socket file descriptor (as int*)
 */
void* receiver_thread(void *arg) {
    int sock = *(int *)arg;
    char recv_buffer[65536];  // 64KB receive buffer
    
    while (keep_running) {
        // PART A1: Using recv() - TWO-COPY IMPLEMENTATION  
        // Copy 1: Network interface card (NIC) → Kernel space buffer
        // Copy 2: Kernel space buffer → User space buffer (recv_buffer)
        ssize_t bytes_received = recv(sock, recv_buffer, sizeof(recv_buffer), 0);
        
        if (bytes_received < 0) {
            if (errno == EINTR) continue;  // Interrupted, try again
            perror("recv() failed");
            break;
        }
        
        if (bytes_received == 0) {
            printf("Server closed connection\n");
            break;
        }
        
        // Update statistics
        pthread_mutex_lock(&stats_mutex);
        total_bytes_received += bytes_received;
        total_messages_received++;
        pthread_mutex_unlock(&stats_mutex);
        
        // We could deserialize here to verify data, but for performance
        // testing we just count bytes
    }
    
    return NULL;
}

/**
 * print_statistics - Calculate and print throughput and latency
 */
void print_statistics(int duration) {
    double elapsed_time = duration;
    
    pthread_mutex_lock(&stats_mutex);
    uint64_t total_bytes = total_bytes_received;
    uint64_t total_msgs = total_messages_received;
    pthread_mutex_unlock(&stats_mutex);
    
    // Calculate throughput in Gbps
    double throughput_gbps = (total_bytes * 8.0) / (elapsed_time * 1e9);
    
    // Calculate average latency (microseconds per message)
    double avg_latency_us = 0;
    if (total_msgs > 0) {
        avg_latency_us = (elapsed_time * 1e6) / total_msgs;
    }
    
    printf("\n=== Statistics ===\n");
    printf("Duration: %.2f seconds\n", elapsed_time);
    printf("Total bytes received: %lu\n", total_bytes);
    printf("Total messages received: %lu\n", total_msgs);
    printf("Throughput: %.6f Gbps\n", throughput_gbps);
    printf("Average latency: %.2f µs\n", avg_latency_us);
}

/**
 * main - Client main function
 * Usage: ./client <server_ip> <port> <duration_seconds> <num_threads>
 */
int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <duration_seconds> <num_threads>\n", argv[0]);
        fprintf(stderr, "Example: %s 192.168.1.2 8080 10 4\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    char *server_ip = argv[1];
    int port = atoi(argv[2]);
    int duration = atoi(argv[3]);
    int num_threads = atoi(argv[4]);
    
    printf("=== Part A1: Two-Copy Client (send/recv) ===\n");
    printf("Server: %s:%d\n", server_ip, port);
    printf("Duration: %d seconds\n", duration);
    printf("Number of threads: %d\n", num_threads);
    
    // Arrays to hold socket FDs and pthread IDs
    int *sockets = malloc(num_threads * sizeof(int));
    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    
    if (!sockets || !threads) {
        perror("Failed to allocate memory");
        exit(EXIT_FAILURE);
    }
    
    // Create connections and threads
    for (int i = 0; i < num_threads; i++) {
        // Create socket
        sockets[i] = socket(AF_INET, SOCK_STREAM, 0);
        if (sockets[i] < 0) {
            perror("socket() failed");
            exit(EXIT_FAILURE);
        }
        
        // Setup server address
        struct sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port);
        
        if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
            perror("inet_pton() failed");
            exit(EXIT_FAILURE);
        }
        
        // Connect to server
        printf("Thread %d: Connecting to server...\n", i);
        if (connect(sockets[i], (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
            perror("connect() failed");
            exit(EXIT_FAILURE);
        }
        printf("Thread %d: Connected!\n", i);
        
        // Create receiver thread
        if (pthread_create(&threads[i], NULL, receiver_thread, &sockets[i]) != 0) {
            perror("pthread_create() failed");
            exit(EXIT_FAILURE);
        }
    }
    
    printf("\nAll threads started. Receiving data for %d seconds...\n", duration);
    
    // Record start time
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    // Run for specified duration
    sleep(duration);
    
    // Record end time
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    // Stop all threads
    keep_running = 0;
    
    printf("Duration complete. Stopping threads...\n");
    
    // Close all sockets (this will cause recv() to return)
    for (int i = 0; i < num_threads; i++) {
        shutdown(sockets[i], SHUT_RDWR);
        close(sockets[i]);
    }
    
    // Wait for all threads to finish
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    // Print statistics
    print_statistics(duration);
    
    // Cleanup
    free(sockets);
    free(threads);
    
    return 0;
}

// MT25XXX_PartA3_Server.c
// Zero-Copy Implementation using sendmsg() with MSG_ZEROCOPY flag

#include "MT25016_common.h"
#include <sys/uio.h>
#include <linux/errqueue.h>  // For error queue (zero-copy notifications)

// Global variables for statistics
pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
uint64_t total_bytes_sent = 0;
uint64_t total_messages_sent = 0;

/**
 * client_handler - Thread function using zero-copy send
 * @arg: Pointer to ThreadArg structure
 * 
 * PART A3: ZERO-COPY IMPLEMENTATION
 * Using MSG_ZEROCOPY flag with sendmsg() allows:
 * 1. Kernel pins the user-space pages in memory
 * 2. NIC directly reads from user pages via DMA (Direct Memory Access)
 * 3. NO copying of data whatsoever!
 * 
 * Trade-offs:
 * - Overhead: Page pinning, TLB management, completion notifications
 * - Buffer cannot be modified until kernel confirms transmission
 * - Best for large messages (overhead amortized)
 */
void* client_handler(void *arg) {
    ThreadArg *thread_arg = (ThreadArg *)arg;
    int client_sock = thread_arg->client_socket;
    size_t field_size = thread_arg->message_size / NUM_FIELDS;
    
    printf("[Thread %d] Started (ZERO-COPY). Field size: %zu bytes\n", 
           thread_arg->thread_id, field_size);
    
    // Enable zero-copy on this socket
    int opt = 1;
    if (setsockopt(client_sock, SOL_SOCKET, MSG_ZEROCOPY, &opt, sizeof(opt)) < 0) {   //SO_ZEROCOPY---> MSG_ZEROCOPY
        perror("Warning: SO_ZEROCOPY not supported, falling back to regular send");
        // Continue anyway - some kernels don't support it
    }
    
    // Create message
    Message *msg = create_message(field_size);
    if (!msg) {
        fprintf(stderr, "[Thread %d] Failed to create message\n", thread_arg->thread_id);
        close(client_sock);
        free(thread_arg);
        return NULL;
    }
    
    // Serialize message
    char *serialized_buffer = NULL;
    size_t serialized_size = serialize_message(msg, &serialized_buffer);
    
    if (serialized_size == 0 || !serialized_buffer) {
        fprintf(stderr, "[Thread %d] Serialization failed\n", thread_arg->thread_id);
        free_message(msg);
        close(client_sock);
        free(thread_arg);
        return NULL;
    }
    
    // PART A3: Setup for MSG_ZEROCOPY
    struct iovec iov;
    iov.iov_base = serialized_buffer;
    iov.iov_len = serialized_size;
    
    struct msghdr msg_hdr;
    memset(&msg_hdr, 0, sizeof(msg_hdr));
    msg_hdr.msg_iov = &iov;
    msg_hdr.msg_iovlen = 1;
    
    printf("[Thread %d] Message size: %zu bytes (using MSG_ZEROCOPY)\n", 
           thread_arg->thread_id, serialized_size);
    
    // Send messages repeatedly
    uint32_t send_count = 0;
    while (1) {
        // PART A3: sendmsg() with MSG_ZEROCOPY - ZERO COPIES!
        // The kernel:
        // 1. Pins the pages containing serialized_buffer in memory
        // 2. Passes page references to the NIC driver
        // 3. NIC uses DMA to read directly from our buffer
        // 4. Kernel sends notification when transmission completes
        // 
        // NO data copying occurs!
        ssize_t bytes_sent = sendmsg(client_sock, &msg_hdr, MSG_ZEROCOPY);
        
        if (bytes_sent < 0) {
            if (errno == ECONNRESET || errno == EPIPE) {
                printf("[Thread %d] Client disconnected\n", thread_arg->thread_id);
            } else if (errno == ENOMEM) {
                // Zero-copy requires pinned memory, can run out
                fprintf(stderr, "[Thread %d] Out of pinned memory for zero-copy\n", 
                        thread_arg->thread_id);
            } else {
                perror("[Thread] sendmsg(MSG_ZEROCOPY) failed");
            }
            break;
        }
        
        if (bytes_sent == 0) {
            printf("[Thread %d] Client closed connection\n", thread_arg->thread_id);
            break;
        }
        
        send_count++;
        
        // Update statistics
        pthread_mutex_lock(&stats_mutex);
        total_bytes_sent += bytes_sent;
        total_messages_sent++;
        pthread_mutex_unlock(&stats_mutex);
        
        // Note: In production, you should periodically check the error queue
        // for completion notifications to ensure buffers can be reused.
        // For continuous sending like this, we can skip it as we reuse
        // the same buffer repeatedly.
        
        // Optional: Every N sends, wait for completions
        if (send_count % 1000 == 0) {
            // Could call recvmsg on error queue here to get notifications
            // We'll skip this for simplicity in the assignment
        }
    }
    
    // Cleanup
    free(serialized_buffer);
    free_message(msg);
    close(client_sock);
    free(thread_arg);
    
    printf("[Thread %d] Terminated\n", thread_arg->thread_id);
    return NULL;
}

/**
 * main - Server main function
 * Usage: ./server <port> <message_size>
 */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <port> <message_size_bytes>\n", argv[0]);
        fprintf(stderr, "Example: %s 8080 1024\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    int port = atoi(argv[1]);
    size_t message_size = atoi(argv[2]);
    
    printf("=== Part A3: Zero-Copy Server (MSG_ZEROCOPY) ===\n");
    printf("Port: %d\n", port);
    printf("Message size: %zu bytes\n", message_size);
    printf("Field size per field: %zu bytes\n", message_size / NUM_FIELDS);
    printf("\nNote: MSG_ZEROCOPY requires Linux kernel 4.14+\n");
    printf("If not supported, it will fall back to regular send.\n\n");
    
    // Create listening socket
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("socket() failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt() failed");
        exit(EXIT_FAILURE);
    }
    
    // Bind to address
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        close(server_sock);
        exit(EXIT_FAILURE);
    }
    
    // Listen
    if (listen(server_sock, MAX_CLIENTS) < 0) {
        perror("listen() failed");
        close(server_sock);
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d...\n", port);
    
    int thread_count = 0;
    
    // Main accept loop
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        
        if (client_sock < 0) {
            perror("accept() failed");
            continue;
        }
        
        printf("New client connected from %s:%d\n", 
               inet_ntoa(client_addr.sin_addr), 
               ntohs(client_addr.sin_port));
        
        // Create thread argument
        ThreadArg *arg = (ThreadArg *)malloc(sizeof(ThreadArg));
        if (!arg) {
            perror("Failed to allocate thread argument");
            close(client_sock);
            continue;
        }
        
        arg->client_socket = client_sock;
        arg->thread_id = ++thread_count;
        arg->message_size = message_size;
        
        // Create thread
        pthread_t thread;
        if (pthread_create(&thread, NULL, client_handler, arg) != 0) {
            perror("pthread_create() failed");
            free(arg);
            close(client_sock);
            continue;
        }
        
        pthread_detach(thread);
    }
    
    close(server_sock);
    return 0;
}

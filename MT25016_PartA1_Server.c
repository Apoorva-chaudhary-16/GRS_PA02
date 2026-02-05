// MT25XXX_PartA1_Server.c
// Two-Copy Implementation using send()/recv()

#include "MT25016_common.h"

// Global variables for statistics
pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
uint64_t total_bytes_sent = 0;
uint64_t total_messages_sent = 0;

/**
 * client_handler - Thread function to handle individual client
 * @arg: Pointer to ThreadArg structure
 * 
 * This function:
 * 1. Creates messages with specified field size
 * 2. Serializes them
 * 3. Sends using standard send() - THIS IS WHERE TWO COPIES OCCUR
 * 4. Repeats until client disconnects
 */
void* client_handler(void *arg) {
    ThreadArg *thread_arg = (ThreadArg *)arg;
    int client_sock = thread_arg->client_socket;
    size_t field_size = thread_arg->message_size / NUM_FIELDS;  // Divide total by 8 fields
    
    printf("[Thread %d] Started. Field size: %zu bytes\n", thread_arg->thread_id, field_size);
    
    // Create a message with the specified field size
    Message *msg = create_message(field_size);
    if (!msg) {
        fprintf(stderr, "[Thread %d] Failed to create message\n", thread_arg->thread_id);
        close(client_sock);
        free(thread_arg);
        return NULL;
    }
    
    // Serialize the message once (we'll reuse this buffer)
    char *serialized_buffer = NULL;
    size_t serialized_size = serialize_message(msg, &serialized_buffer);
    
    if (serialized_size == 0 || !serialized_buffer) {
        fprintf(stderr, "[Thread %d] Serialization failed\n", thread_arg->thread_id);
        free_message(msg);
        close(client_sock);
        free(thread_arg);
        return NULL;
    }
    
    printf("[Thread %d] Serialized message size: %zu bytes\n", thread_arg->thread_id, serialized_size);
    
    // Send messages repeatedly until client disconnects
    while (1) {
        // PART A1: Using send() - TWO-COPY IMPLEMENTATION
        // Copy 1: User space buffer (serialized_buffer) → Kernel space buffer
        // Copy 2: Kernel space buffer → Network interface card (NIC) buffer
        ssize_t bytes_sent = send(client_sock, serialized_buffer, serialized_size, 0);
        
        if (bytes_sent < 0) {
            if (errno == ECONNRESET || errno == EPIPE) {
                printf("[Thread %d] Client disconnected\n", thread_arg->thread_id);
            } else {
                perror("[Thread] send() failed");
            }
            break;
        }
        
        if (bytes_sent == 0) {
            printf("[Thread %d] Client closed connection\n", thread_arg->thread_id);
            break;
        }
        
        // Update statistics
        pthread_mutex_lock(&stats_mutex);
        total_bytes_sent += bytes_sent;
        total_messages_sent++;
        pthread_mutex_unlock(&stats_mutex);
    }
    
    // Cleanup
    free(serialized_buffer);
    free_message(msg);
    close(client_sock);
    int thread_id = thread_arg->thread_id;  
    free(thread_arg);

    printf("[Thread %d] Terminated\n", thread_id);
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
    
    printf("=== Part A1: Two-Copy Server (send/recv) ===\n");
    printf("Port: %d\n", port);
    printf("Message size: %zu bytes\n", message_size);
    printf("Field size per field: %zu bytes\n", message_size / NUM_FIELDS);
    
    // Create listening socket
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("socket() failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options to reuse address
    int opt = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt() failed");
        exit(EXIT_FAILURE);
    }
    
    // Bind to address
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;  // Listen on all interfaces
    server_addr.sin_port = htons(port);
    
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        close(server_sock);
        exit(EXIT_FAILURE);
    }
    
    // Listen for connections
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
        
        // Accept new connection - this blocks until a client connects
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
        
        // Create new thread to handle this client
        pthread_t thread;
        if (pthread_create(&thread, NULL, client_handler, arg) != 0) {
            perror("pthread_create() failed");
            free(arg);
            close(client_sock);
            continue;
        }
        
        // Detach thread so it cleans up automatically
        pthread_detach(thread);
    }
    
    close(server_sock);
    return 0;
}

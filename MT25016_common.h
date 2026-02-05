
//MT25016_common.h - Shared definitions for client and server

#ifndef COMMON_H
#define COMMON_H

// Define POSIX feature test macro for clock_gettime() and CLOCK_MONOTONIC
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <stdint.h>

// Configuration constants
#define MAX_CLIENTS 100          // Maximum concurrent clients
#define NUM_FIELDS 8             // Number of fields in message (as per assignment)
#define DEFAULT_PORT 8080        // Default server port
#define SERVER_IP "192.168.1.2"  // Server IP in namespace (will be set via veth)

// Message structure with 8 dynamically allocated string fields
typedef struct {
    char *field1;
    char *field2;
    char *field3;
    char *field4;
    char *field5;
    char *field6;
    char *field7;
    char *field8;
} Message;

// Serialized message format:
// [field1_size][field1_data][field2_size][field2_data]...[field8_size][field8_data]
// Each size is uint32_t (4 bytes)

// Function prototypes for serialization
size_t serialize_message(Message *msg, char **buffer);
int deserialize_message(char *buffer, size_t buffer_size, Message *msg);
void free_message(Message *msg);
Message* create_message(size_t field_size);

// Thread argument structure for server
typedef struct {
    int client_socket;
    int thread_id;
    size_t message_size;  // Total message size for this connection
} ThreadArg;

#endif // COMMON_H

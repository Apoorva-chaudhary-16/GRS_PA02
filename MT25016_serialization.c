// MT25XXX - Replace XXX with your roll number
// serialization.c - Functions to serialize and deserialize messages

#include "MT25016_common.h"

/**
 * create_message - Allocate and initialize a message with given field size
 * @field_size: Size of each field in bytes (all fields same size for consistency)
 * 
 * Returns: Pointer to allocated Message, or NULL on failure
 */
Message* create_message(size_t field_size) {
    Message *msg = (Message *)malloc(sizeof(Message));
    if (!msg) {
        perror("Failed to allocate message structure");
        return NULL;
    }
    
    // Allocate each of the 8 fields
    msg->field1 = (char *)malloc(field_size);
    msg->field2 = (char *)malloc(field_size);
    msg->field3 = (char *)malloc(field_size);
    msg->field4 = (char *)malloc(field_size);
    msg->field5 = (char *)malloc(field_size);
    msg->field6 = (char *)malloc(field_size);
    msg->field7 = (char *)malloc(field_size);
    msg->field8 = (char *)malloc(field_size);
    
    // Check if all allocations succeeded
    if (!msg->field1 || !msg->field2 || !msg->field3 || !msg->field4 ||
        !msg->field5 || !msg->field6 || !msg->field7 || !msg->field8) {
        perror("Failed to allocate message fields");
        free_message(msg);
        return NULL;
    }
    
    // Initialize fields with some data (for testing purposes)
    // In production, you'd fill this with actual data
    memset(msg->field1, 'A', field_size);
    memset(msg->field2, 'B', field_size);
    memset(msg->field3, 'C', field_size);
    memset(msg->field4, 'D', field_size);
    memset(msg->field5, 'E', field_size);
    memset(msg->field6, 'F', field_size);
    memset(msg->field7, 'G', field_size);
    memset(msg->field8, 'H', field_size);
    
    return msg;
}

/**
 * serialize_message - Pack message into contiguous buffer for transmission
 * @msg: Pointer to Message structure
 * @buffer: Pointer to buffer pointer (will be allocated by this function)
 * 
 * Format: [size1][data1][size2][data2]...[size8][data8]
 * Each size is uint32_t (4 bytes)
 * 
 * Returns: Total size of serialized buffer, or 0 on failure
 */
size_t serialize_message(Message *msg, char **buffer) {
    if (!msg || !buffer) {
        fprintf(stderr, "Invalid arguments to serialize_message\n");
        return 0;
    }
    
    // Calculate sizes of each field
    uint32_t size1 = strlen(msg->field1);
    uint32_t size2 = strlen(msg->field2);
    uint32_t size3 = strlen(msg->field3);
    uint32_t size4 = strlen(msg->field4);
    uint32_t size5 = strlen(msg->field5);
    uint32_t size6 = strlen(msg->field6);
    uint32_t size7 = strlen(msg->field7);
    uint32_t size8 = strlen(msg->field8);
    
    // Calculate total buffer size needed
    // 8 fields × (4 bytes for size + field data)
    size_t total_size = (sizeof(uint32_t) + size1) +
                        (sizeof(uint32_t) + size2) +
                        (sizeof(uint32_t) + size3) +
                        (sizeof(uint32_t) + size4) +
                        (sizeof(uint32_t) + size5) +
                        (sizeof(uint32_t) + size6) +
                        (sizeof(uint32_t) + size7) +
                        (sizeof(uint32_t) + size8);
    
    // Allocate buffer
    *buffer = (char *)malloc(total_size);
    if (!*buffer) {
        perror("Failed to allocate serialization buffer");
        return 0;
    }
    
    // Pack data into buffer
    char *ptr = *buffer;
    
    // Field 1
    memcpy(ptr, &size1, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field1, size1);
    ptr += size1;
    
    // Field 2
    memcpy(ptr, &size2, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field2, size2);
    ptr += size2;
    
    // Field 3
    memcpy(ptr, &size3, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field3, size3);
    ptr += size3;
    
    // Field 4
    memcpy(ptr, &size4, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field4, size4);
    ptr += size4;
    
    // Field 5
    memcpy(ptr, &size5, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field5, size5);
    ptr += size5;
    
    // Field 6
    memcpy(ptr, &size6, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field6, size6);
    ptr += size6;
    
    // Field 7
    memcpy(ptr, &size7, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field7, size7);
    ptr += size7;
    
    // Field 8
    memcpy(ptr, &size8, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, msg->field8, size8);
    ptr += size8;
    
    return total_size;
}

/**
 * deserialize_message - Unpack buffer into Message structure
 * @buffer: Serialized data buffer
 * @buffer_size: Size of buffer
 * @msg: Pointer to Message structure (must be allocated by caller)
 * 
 * Returns: 0 on success, -1 on failure
 */
int deserialize_message(char *buffer, size_t buffer_size, Message *msg) {
    if (!buffer || !msg || buffer_size == 0) {
        fprintf(stderr, "Invalid arguments to deserialize_message\n");
        return -1;
    }
    
    char *ptr = buffer;
    size_t bytes_read = 0;
    uint32_t field_size;
    
    // Unpack Field 1
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field1 = (char *)malloc(field_size + 1);  // +1 for null terminator
    memcpy(msg->field1, ptr, field_size);
    msg->field1[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 2
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field2 = (char *)malloc(field_size + 1);
    memcpy(msg->field2, ptr, field_size);
    msg->field2[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 3
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field3 = (char *)malloc(field_size + 1);
    memcpy(msg->field3, ptr, field_size);
    msg->field3[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 4
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field4 = (char *)malloc(field_size + 1);
    memcpy(msg->field4, ptr, field_size);
    msg->field4[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 5
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field5 = (char *)malloc(field_size + 1);
    memcpy(msg->field5, ptr, field_size);
    msg->field5[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 6
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field6 = (char *)malloc(field_size + 1);
    memcpy(msg->field6, ptr, field_size);
    msg->field6[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 7
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field7 = (char *)malloc(field_size + 1);
    memcpy(msg->field7, ptr, field_size);
    msg->field7[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    // Unpack Field 8
    if (bytes_read + sizeof(uint32_t) > buffer_size) return -1;
    memcpy(&field_size, ptr, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    bytes_read += sizeof(uint32_t);
    
    if (bytes_read + field_size > buffer_size) return -1;
    msg->field8 = (char *)malloc(field_size + 1);
    memcpy(msg->field8, ptr, field_size);
    msg->field8[field_size] = '\0';
    ptr += field_size;
    bytes_read += field_size;
    
    return 0;
}

/**
 * free_message - Free all memory associated with a Message
 * @msg: Pointer to Message structure
 */
void free_message(Message *msg) {
    if (!msg) return;
    
    if (msg->field1) free(msg->field1);
    if (msg->field2) free(msg->field2);
    if (msg->field3) free(msg->field3);
    if (msg->field4) free(msg->field4);
    if (msg->field5) free(msg->field5);
    if (msg->field6) free(msg->field6);
    if (msg->field7) free(msg->field7);
    if (msg->field8) free(msg->field8);
    
    free(msg);
}

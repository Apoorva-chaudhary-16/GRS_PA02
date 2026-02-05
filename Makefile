# MT25016 - Replace 016 with your roll number
# Makefile for PA02 - Network I/O Analysis

CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread

# Object files
SERIALIZATION_OBJ = MT25016_serialization.o

# Server executables
SERVER_A1 = MT25016_PartA1_Server
SERVER_A2 = MT25016_PartA2_Server
SERVER_A3 = MT25016_PartA3_Server

# Client executables
CLIENT_A1 = MT25016_PartA1_Client
CLIENT_A2 = MT25016_PartA2_Client
CLIENT_A3 = MT25016_PartA3_Client

# All targets
ALL_SERVERS = $(SERVER_A1) $(SERVER_A2) $(SERVER_A3)
ALL_CLIENTS = $(CLIENT_A1) $(CLIENT_A2) $(CLIENT_A3)
ALL_TARGETS = $(ALL_SERVERS) $(ALL_CLIENTS)

# Default target - build everything
all: $(ALL_TARGETS)
	@echo ""
	@echo "=== Build Complete ==="
	@echo "Servers: $(ALL_SERVERS)"
	@echo "Clients: $(ALL_CLIENTS)"
	@echo ""

# Compile serialization object file
MT25016_serialization.o: MT25016_serialization.c MT25016_common.h
	$(CC) $(CFLAGS) -c MT25016_serialization.c -o MT25016_serialization.o

# Part A1 - Two-Copy Implementation
$(SERVER_A1): MT25016_PartA1_Server.c $(SERIALIZATION_OBJ) MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA1_Server.c $(SERIALIZATION_OBJ) -o $(SERVER_A1) $(LDFLAGS)

$(CLIENT_A1): MT25016_PartA1_Client.c MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA1_Client.c -o $(CLIENT_A1) $(LDFLAGS)

# Part A2 - One-Copy Implementation
$(SERVER_A2): MT25016_PartA2_Server.c $(SERIALIZATION_OBJ) MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA2_Server.c $(SERIALIZATION_OBJ) -o $(SERVER_A2) $(LDFLAGS)

$(CLIENT_A2): MT25016_PartA2_Client.c MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA2_Client.c -o $(CLIENT_A2) $(LDFLAGS)

# Part A3 - Zero-Copy Implementation
$(SERVER_A3): MT25016_PartA3_Server.c $(SERIALIZATION_OBJ) MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA3_Server.c $(SERIALIZATION_OBJ) -o $(SERVER_A3) $(LDFLAGS)

$(CLIENT_A3): MT25016_PartA3_Client.c MT25016_common.h
	$(CC) $(CFLAGS) MT25016_PartA3_Client.c -o $(CLIENT_A3) $(LDFLAGS)

# Individual build targets
a1: $(SERVER_A1) $(CLIENT_A1)
	@echo "Built Part A1 (Two-Copy)"

a2: $(SERVER_A2) $(CLIENT_A2)
	@echo "Built Part A2 (One-Copy)"

a3: $(SERVER_A3) $(CLIENT_A3)
	@echo "Built Part A3 (Zero-Copy)"

# Clean build artifacts
clean:
	rm -f $(ALL_TARGETS) $(SERIALIZATION_OBJ)
	@echo "Cleaned all build artifacts"

# Clean and rebuild
rebuild: clean all

# Help target
help:
	@echo "Available targets:"
	@echo "  all      - Build all implementations (default)"
	@echo "  a1       - Build Part A1 only (Two-Copy)"
	@echo "  a2       - Build Part A2 only (One-Copy)"
	@echo "  a3       - Build Part A3 only (Zero-Copy)"
	@echo "  clean    - Remove all build artifacts"
	@echo "  rebuild  - Clean and build all"
	@echo "  help     - Show this help message"

.PHONY: all a1 a2 a3 clean rebuild help

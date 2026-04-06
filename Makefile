# Compiler
CXX = g++
CXXFLAGS = -std=c++17 -Wall -fPIC

# Base path
BASE = /home/as/HMIProject/CommDrivers/EthernetDriver

# Directories
LIB_DIR = $(BASE)/source/Lib
LIB_SRC_DIR = $(LIB_DIR)/source
LIB_INC_DIR = $(LIB_DIR)/include

TAG_INC_DIR = /home/as/HMIProject/TagServer/source/include

SRC_DIR = $(BASE)/source
OUT_DIR = $(BASE)/output

# Files
TCPUDP_SRC = $(LIB_SRC_DIR)/tcpudp.cpp
TCPUDP_OBJ = $(LIB_DIR)/tcpudp.o
TCPUDP_SO = $(LIB_DIR)/libTcpudp.so

CLIENT_SRC = $(SRC_DIR)/nclient.cpp
CLIENT_BIN = $(OUT_DIR)/Client

SERVER_SRC = $(SRC_DIR)/RawServer.cpp
SERVER_BIN = $(OUT_DIR)/Server

# Include paths
INCLUDES = -I$(LIB_INC_DIR) -I$(TAG_INC_DIR)

# Default target
all: $(TCPUDP_SO) $(CLIENT_BIN) $(SERVER_BIN)

# Step 1: Compile tcpudp.cpp → object file
$(TCPUDP_OBJ): $(TCPUDP_SRC) $(LIB_INC_DIR)/tcpudp.h $(TAG_INC_DIR)/ErrorEnum.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $(TCPUDP_SRC) -o $(TCPUDP_OBJ)

# Step 2: Create shared library libTcpudp.so
$(TCPUDP_SO): $(TCPUDP_OBJ)
	$(CXX) -shared -o $(TCPUDP_SO) $(TCPUDP_OBJ)

# Step 3: Build Client (link with shared library)
$(CLIENT_BIN): $(CLIENT_SRC) $(TCPUDP_SO)
	@mkdir -p $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(CLIENT_BIN) $(CLIENT_SRC) \
	-L$(LIB_DIR) -lTcpudp -Wl,-rpath=$(LIB_DIR)

# Step 4: Build Server (independent)
$(SERVER_BIN): $(SERVER_SRC)
	@mkdir -p $(OUT_DIR)
	$(CXX) $(CXXFLAGS) -o $(SERVER_BIN) $(SERVER_SRC)

# Clean
clean:
	rm -f $(LIB_DIR)/*.o
	rm -f $(LIB_DIR)/*.so
	rm -f $(OUT_DIR)/*

.PHONY: all clean

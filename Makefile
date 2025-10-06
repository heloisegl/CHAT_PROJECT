# -----------------------------
# Variáveis do Compilador
# -----------------------------
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -I./lib/include -I./include
LDFLAGS := -lpthread
CPPFLAGS := -MMD -MP # Gera arquivos de dependência (.d)

# -----------------------------
# Estrutura de Diretórios
# -----------------------------
SRC_DIR := src
LIB_SRC_DIR := lib/src
BUILD_DIR := build
BIN_DIR := bin

# -----------------------------
# Arquivos Fonte e Objeto
# -----------------------------
SRCS := $(wildcard $(SRC_DIR)/*.cpp)
LIB_SRCS := $(wildcard $(LIB_SRC_DIR)/*.cpp)

OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))
LIB_OBJS := $(patsubst $(LIB_SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(LIB_SRCS))

DEPS := $(OBJS:.o=.d) $(LIB_OBJS:.o=.d)

# -----------------------------
# Executáveis
# -----------------------------
SERVER_EXE := $(BIN_DIR)/server
CLIENT_EXE := $(BIN_DIR)/client
TEST_LOGGER_EXE := $(BIN_DIR)/test_logger

# -----------------------------
# Alvos Principais (Targets)
# -----------------------------
.PHONY: all clean test

# 'make' ou 'make all' compila o cliente e o servidor
all: $(SERVER_EXE) $(CLIENT_EXE)

# 'make test' compila o programa de teste da biblioteca de log
test: $(TEST_LOGGER_EXE)

# -----------------------------
# Regras de Linkagem (Criação dos Executáveis)
# -----------------------------
$(SERVER_EXE): $(BUILD_DIR)/server.o $(LIB_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Servidor compilado com sucesso: $@"

$(CLIENT_EXE): $(BUILD_DIR)/client.o $(LIB_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Cliente compilado com sucesso: $@"

$(TEST_LOGGER_EXE): test_logger.cpp $(LIB_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Teste do logger compilado com sucesso: $@"

# -----------------------------
# Regras de Compilação (Criação dos Arquivos Objeto .o)
# -----------------------------
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c -o $@ $<

$(BUILD_DIR)/%.o: $(LIB_SRC_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c -o $@ $<

# -----------------------------
# Limpeza
# -----------------------------
clean:
	@echo "Limpando arquivos de build..."
	@rm -rf $(BUILD_DIR) $(BIN_DIR)

# -----------------------------
# Inclusão de Dependências
# -----------------------------
-include $(DEPS)
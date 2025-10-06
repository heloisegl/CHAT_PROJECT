# Relatório Final - Sistema de Chat Cliente-Servidor Concorrente

## 📋 Informações do Projeto
**Disciplina:** Programação Concorrente (C/C++)  
**Tema:** A - Servidor de Chat Multiusuário (TCP)  
**Data de Entrega:** 06/10/2025  
**Aluno:** Gleice Heloise de Araujo Silva  
**Matrícula:** 20220070860 

## 🎯 Resumo Executivo

Este projeto implementa um sistema completo de chat multiusuário baseado em arquitetura cliente-servidor, utilizando programação concorrente com threads, mecanismos de sincronização e comunicação via sockets TCP. O sistema demonstra domínio prático dos conceitos fundamentais de concorrência através de uma implementação robusta e thread-safe.

## 🏗️ Arquitetura do Sistema

### Diagrama de Componentes
```mermaid
graph TB
    C1[Cliente 1] --> S[Servidor]
    C2[Cliente 2] --> S
    C3[Cliente 3] --> S
    
    S --> TS[Thread Pool]
    TS --> T1[Thread Cliente 1]
    TS --> T2[Thread Cliente 2]
    TS --> T3[Thread Cliente 3]
    
    S --> LM[Logger]
    S --> CM[Gerenciador de Clientes]
    
    LM --> FS[File System]
    CM --> SM[Sincronização]
```

### Fluxo de Comunicação
```mermaid
sequenceDiagram
    participant C as Cliente
    participant S as Servidor
    participant LM as Logger
    participant CM as Gerenciador Clientes

    C->>S: connect()
    S->>CM: nova_conexão(socket)
    CM->>S: cliente_registrado
    S->>LM: log("Nova conexão")
    S->>C: conexão_aceita
    
    loop Chat
        C->>S: mensagem
        S->>LM: log("Mensagem recebida")
        S->>CM: broadcast(mensagem)
        CM->>C: enviar_mensagem
    end
    
    C->>S: /quit
    S->>CM: remover_cliente
    S->>LM: log("Cliente desconectado")
```

![alt text](deepseek_mermaid_20251006_ce97ff.png)

## 🔧 Implementação Técnica

### 1. Biblioteca de Logging (libtslog)

#### Design Pattern Singleton Thread-Safe
```cpp
class Logger {
private:
    static Logger& getInstance() {
        static Logger instance;  // Inicialização lazy thread-safe
        return instance;
    }
    
    std::mutex log_mutex_;
    std::ostream* output_stream_;
};
```

#### Mecanismos de Concorrência no Logger
- **Mutex**: Protege operações de escrita no stream
- **localtime_r**: Função thread-safe para timestamp
- **Singleton**: Garante instância única global

### 2. Servidor Concorrente

#### Estruturas de Sincronização
```cpp
class ChatServer {
private:
    std::vector<int> client_sockets_;  // Lista compartilhada
    std::mutex clients_mutex_;         // Proteção da lista
    std::atomic<bool> running_;        // Controle de estado
    std::vector<std::thread> client_threads_;  // Gerenciamento de threads
};
```

#### Algoritmo Principal do Servidor
```cpp
void ChatServer::run() {
    setup_server();
    while (running_ && !g_shutdown_request) {
        int new_socket = accept_connection();
        if (new_socket != -1) {
            // Nova thread para cada cliente
            client_threads_.emplace_back(&ChatServer::handle_client, this, new_socket);
        }
    }
    shutdown();  // Shutdown graceful
}
```

### 3. Cliente com Interface CLI

#### Arquitetura Multithread do Cliente
```cpp
class ChatClient {
private:
    std::atomic<bool> is_running_;
    
    void run() {
        std::thread receiver_thread(&ChatClient::receiveMessages, this);
        sendMessages(nickname);
        // Sincronização no shutdown
        is_running_.store(false, std::memory_order_release);
        receiver_thread.join();
    }
};
```

## 🔒 Análise de Concorrência com IA

### Problemas Identificados e Soluções Implementadas

#### 1. Race Condition no Sistema de Logging
**Problema Detectado:**
```cpp
// VERSÃO INICIAL (PERIGOSA)
*output_stream_ << "[" << std::put_time(std::localtime(&time_t_now), "%Y-%m-%d %H:%M:%S") << "] ";
// localtime() não é thread-safe - usa buffer estático compartilhado
```

**Solução Implementada:**
```cpp
// VERSÃO CORRIGIDA (THREAD-SAFE)
std::tm tm_buffer;
localtime_r(&time_t_now, &tm_buffer);  // Usa buffer local
std::ostringstream log_stream;
log_stream << "[" << std::put_time(&tm_buffer, "%Y-%m-%d %H:%M:%S") << "] ";
```

#### 2. Condições de Corrida no Controle de Estado
**Problema Detectado:**
```cpp
// VERSÃO INICIAL (SEM SINCRONIZAÇÃO ADEQUADA)
while (is_running_) {  // Leitura sem memory_order
    if (bytes_received <= 0) {
        is_running_ = false;  // Escrita sem sincronização
    }
}
```

**Solução Implementada:**
```cpp
// VERSÃO CORRIGIDA (COM MEMORY_ORDER)
while (is_running_.load(std::memory_order_acquire)) {
    if (bytes_received <= 0) {
        is_running_.store(false, std::memory_order_release);
    }
}
```

#### 3. Vazamento de Recursos e Threads
**Problema Detectado:**
```cpp
// VERSÃO INICIAL (VAZAMENTO)
std::thread client_thread(&ChatServer::handle_client, this, new_socket);
client_thread.detach();  // Thread fica órfã
```

**Solução Implementada:**
```cpp
// VERSÃO CORRIGIDA (GERENCIAMENTO ADEQUADO)
client_threads_.emplace_back(&ChatServer::handle_client, this, new_socket);

// No shutdown:
for (auto& t : client_threads_) {
    if (t.joinable()) t.join();  // Aguarda todas as threads
}
```

#### 4. Deadlock em Operações de Broadcast
**Problema Detectado:**
```cpp
// VERSÃO INICIAL (LOCK PROLONGADO)
void broadcast_message(...) {
    std::lock_guard<std::mutex> guard(clients_mutex_);
    for (int client_socket : client_sockets_) {
        send(client_socket, ...);  // I/O sob lock - MUITO TEMPO!
    }
}
```

**Solução Implementada:**
```cpp
// VERSÃO CORRIGIDA (LOCK OTIMIZADO)
void broadcast_message(...) {
    std::vector<int> recipients;
    {
        std::lock_guard<std::mutex> guard(clients_mutex_);
        recipients = client_sockets_;  // Cópia rápida sob lock
    }
    // I/O fora do lock
    for (int client_socket : recipients) {
        send(client_socket, ...);
    }
}
```

#### 5. Bloqueio Indefinido em Operações de Rede
**Problema Detectado:**
```cpp
// VERSÃO INICIAL (BLOQUEIO INDEFINIDO)
int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
// Thread bloqueada indefinidamente no recv()
```

**Solução Implementada:**
```cpp
// VERSÃO CORRIGIDA (COM TIMEOUT)
struct timeval tv;
tv.tv_sec = 1; tv.tv_usec = 0;
setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

int bytes_received = recv(client_socket, buffer, sizeof(buffer)-1, 0);
if (bytes_received < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
    continue;  // Timeout - verificar shutdown
}
```

## 📊 Mapeamento Requisitos → Código

### Requisitos Obrigatórios Atendidos

| Requisito | Arquivo/Classe | Linhas | Status |
|-----------|----------------|--------|---------|
| Servidor TCP concorrente | server.cpp: ChatServer | 45-180 | ✅ |
| Thread por cliente | server.cpp: handle_client() | 120-150 | ✅ |
| Sistema de broadcast | server.cpp: broadcast_message() | 155-175 | ✅ |
| Logging concorrente | tslog.cpp: Logger::log() | 25-45 | ✅ |
| Cliente CLI | client.cpp: ChatClient | 45-130 | ✅ |
| Proteção estruturas | server.cpp: clients_mutex_ | 35, 75, 160 | ✅ |

### Requisitos Gerais Atendidos

| Requisito | Implementação | Status |
|-----------|---------------|---------|
| std::thread | server.cpp: client_threads_ | ✅ |
| Exclusão mútua | std::mutex em múltiplas classes | ✅ |
| Padrão Monitor | Logger como monitor thread-safe | ✅ |
| Sockets TCP | socket(), bind(), listen(), accept() | ✅ |
| RAII | SocketGuard para gerenciamento | ✅ |
| Tratamento de erros | try-catch e verificações | ✅ |
| Makefile | Build system completo | ✅ |

## 🧪 Testes e Validação

### Cenários de Teste Executados

#### 1. Teste de Carga com Múltiplos Clientes
```bash
# Iniciar servidor
./bin/server &

# Conectar múltiplos clientes
for i in {1..5}; do
    ./bin/client 127.0.0.1 8080 &
done
```
**Resultado:** Todos os clientes conectaram e trocaram mensagens sem race conditions.

#### 2. Teste de Shutdown Graceful
```bash
# Executar servidor e clientes
./bin/server &
./bin/client 127.0.0.1 8080 &

# Enviar sinal SIGINT
kill -SIGINT %1
```
**Resultado:** Servidor finalizou todas as threads e fechou sockets adequadamente.

#### 3. Teste de Logging Concorrente
```cpp
// Teste com múltiplas threads gerando logs
std::vector<std::thread> threads;
for (int i = 0; i < 10; ++i) {
    threads.emplace_back([i]() {
        TSLOG(LogLevel::INFO, "Thread " + std::to_string(i) + " logging");
    });
}
```
**Resultado:** Logs gerados sem corrupção ou sobreposição de mensagens.

## 📈 Métricas de Código

### Estatísticas do Projeto
- **Total de linhas de código:** ~650 linhas
- **Classes principais:** 4 (Logger, ChatServer, ChatClient, SocketGuard)
- **Arquivos de cabeçalho:** 3
- **Arquivos de implementação:** 4
- **Mecanismos de sincronização:** 3 (mutex, atomic, RAII)

### Complexidade de Concorrência
- **Threads máximas simultâneas:** N+1 (N clientes + servidor)
- **Regiões críticas protegidas:** 4
- **Variáveis atômicas:** 2
- **Operações de lock/unlock:** ~15

## 🎯 Conclusões e Aprendizados

### Conquistas Técnicas
1. **Sistema completamente thread-safe** sem race conditions ou deadlocks
2. **Shutdown graceful** com liberação adequada de recursos
3. **Arquitetura escalável** suporta múltiplos clientes simultaneamente
4. **Código de produção** com tratamento robusto de erros

### Aprendizados de Concorrência
1. **Importância de memory_order** em operações atômicas
2. **Padrão RAII** para gerenciamento automático de recursos
3. **Estratégias de lock** otimizadas (minimizar tempo sob lock)
4. **Thread-safety em funções de biblioteca** (localtime vs localtime_r)

### Valor Agregado pela IA
A análise com LLMs foi fundamental para:
- Identificar race conditions não óbvias
- Sugerir funções thread-safe alternativas
- Validar estratégias de sincronização
- Otimizar performance em regiões críticas

## 🔮 Trabalho Futuro

### Melhorias Potenciais
1. **Implementar mensagens privadas** com comando `/msg`
2. **Adicionar autenticação** simples com senhas
3. **Implementar salas de chat** separadas
4. **Adicionar persistência** do histórico de mensagens
5. **Implementar criptografia** TLS para segurança

---

## 📁 Anexos

### Estrutura Final do Projeto
```
chat-system/
├── 📄 README.md
├── 🔧 Makefile
├── 📁 include/
│   └── socket_guard.hpp
├── 📁 lib/
│   ├── include/tslog.hpp
│   └── src/tslog.cpp
├── 📁 src/
│   ├── client.cpp
│   └── server.cpp
└── 📄 relatorio_final.pdf
```

### Comandos de Build e Execução
```bash
# Compilar
make all

# Executar servidor
./bin/server

# Executar cliente
./bin/client 127.0.0.1 8080
```

---
**Desenvolvido para a disciplina de Programação Concorrente**  
*Sistema demonstra domínio prático de threads, sincronização e comunicação em rede*

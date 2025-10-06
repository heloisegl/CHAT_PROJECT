#include "tslog.hpp"
#include "socket_guard.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <atomic>
#include <csignal>
#include <cerrno>
#include <sys/time.h>

std::atomic<bool> g_shutdown_request(false);

void signal_handler(int signal) {
    if (signal == SIGINT) {
        g_shutdown_request.store(true, std::memory_order_release);
    }
}

class ChatServer {
public:
    ChatServer(int port) : port_(port), server_fd_(-1), running_(false) {}

    ~ChatServer() {
        if (server_fd_ != -1) {
            close(server_fd_);
        }
    }

    void run() {
        setup_server();
        running_ = true;
        TSLOG(LogLevel::INFO, "Servidor escutando na porta " + std::to_string(port_));

        while (running_ && !g_shutdown_request.load(std::memory_order_acquire)) {
            int new_socket = accept_connection();
            if (new_socket != -1) {
                client_threads_.emplace_back(&ChatServer::handle_client, this, new_socket);
            } else if (g_shutdown_request.load(std::memory_order_acquire)) {
                running_ = false;
            }
        }
        shutdown();
    }

private:
    void setup_server();
    int accept_connection();
    void handle_client(int client_socket);
    void broadcast_message(const std::string& message, int sender_socket);
    void remove_client(int client_socket);
    void shutdown();

    int port_;
    int server_fd_;
    std::vector<int> client_sockets_;
    std::mutex clients_mutex_;
    std::vector<std::thread> client_threads_;
    std::atomic<bool> running_;
};

void ChatServer::setup_server() {
    struct sockaddr_in address;
    int opt = 1;

    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ == 0) throw std::runtime_error("Falha ao criar socket");

    if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        throw std::runtime_error("Falha em setsockopt(SO_REUSEADDR)");
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);

    if (bind(server_fd_, (struct sockaddr *)&address, sizeof(address)) < 0) {
        throw std::runtime_error("Falha no bind");
    }
    if (listen(server_fd_, 10) < 0) throw std::runtime_error("Falha no listen");
}

int ChatServer::accept_connection() {
    int new_socket = accept(server_fd_, nullptr, nullptr);
    if (new_socket < 0) {
        if (!g_shutdown_request.load(std::memory_order_acquire)) {
            TSLOG(LogLevel::WARNING, "Falha ao aceitar conexão");
        }
        return -1;
    }
    TSLOG(LogLevel::INFO, "Nova conexão aceita com socket " + std::to_string(new_socket));
    {
        std::lock_guard<std::mutex> guard(clients_mutex_);
        client_sockets_.push_back(new_socket);
    }
    return new_socket;
}

void ChatServer::handle_client(int client_socket) {
    SocketGuard sg(client_socket);
    char buffer[1024] = {0};

    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    while (!g_shutdown_request.load(std::memory_order_acquire)) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

        if (bytes_received < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
            TSLOG(LogLevel::WARNING, "recv() falhou para cliente " + std::to_string(client_socket) + ": " + strerror(errno));
            break;
        }
        if (bytes_received == 0) {
            TSLOG(LogLevel::INFO, "Cliente " + std::to_string(client_socket) + " desconectado.");
            break;
        }

        std::string message(buffer, bytes_received);
        broadcast_message(message, client_socket);
    }
    remove_client(client_socket);
}

void ChatServer::broadcast_message(const std::string& message, int sender_socket) {
    std::vector<int> recipients;
    std::vector<int> disconnected_clients;
    {
        std::lock_guard<std::mutex> guard(clients_mutex_);
        recipients = client_sockets_;
    }

    for (int client_fd : recipients) {
        if (client_fd != sender_socket) {
            if (send(client_fd, message.c_str(), message.length(), 0) < 0) {
                disconnected_clients.push_back(client_fd);
            }
        }
    }
    for (int dead_socket : disconnected_clients) {
        remove_client(dead_socket);
    }
}

void ChatServer::remove_client(int client_socket) {
    std::lock_guard<std::mutex> guard(clients_mutex_);
    client_sockets_.erase(
        std::remove(client_sockets_.begin(), client_sockets_.end(), client_socket),
        client_sockets_.end());
}

void ChatServer::shutdown() {
    TSLOG(LogLevel::INFO, "Aguardando threads dos clientes finalizarem...");
    close(server_fd_);
    server_fd_ = -1;

    for (auto& t : client_threads_) {
        if (t.joinable()) t.join();
    }
    
    std::lock_guard<std::mutex> guard(clients_mutex_);
    for (int sock : client_sockets_) close(sock);
    client_sockets_.clear();
}

int main() {
    constexpr int PORT = 8080;
    signal(SIGINT, signal_handler);
    try {
        ChatServer server(PORT);
        server.run();
    } catch (const std::exception& e) {
        TSLOG(LogLevel::ERROR, "Exceção fatal ao iniciar o servidor: " + std::string(e.what()));
        return EXIT_FAILURE;
    }
    return 0;
}
#include "tslog.hpp"
#include "socket_guard.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

class ChatClient {
public:
    ChatClient() : sock_(-1) { is_running_.store(false); }

    void connectToServer(const std::string& server_ip, int port) {
        struct sockaddr_in serv_addr;
        sock_ = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_ < 0) throw std::runtime_error("Erro na criação do socket");

        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(port);

        if (inet_pton(AF_INET, server_ip.c_str(), &serv_addr.sin_addr) <= 0) {
            throw std::runtime_error("Endereço de IP inválido ou não suportado");
        }
        if (connect(sock_, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            throw std::runtime_error("Conexão falhou");
        }
    }

    void run() {
        SocketGuard sg(sock_);
        std::cout << "Conectado ao servidor de chat!" << std::endl;
        std::string nickname;
        std::cout << "Digite seu nome de usuário: ";
        std::getline(std::cin, nickname);
        std::cout << "\nBem-vindo(a), " << nickname << "! Chat iniciado." << std::endl;
        std::cout << "Digite sua mensagem e pressione Enter. Para sair, digite /quit.\n" << std::endl;

        is_running_.store(true, std::memory_order_release);
        std::thread receiver_thread(&ChatClient::receiveMessages, this);
        sendMessages(nickname);

        is_running_.store(false, std::memory_order_release);
        shutdown(sock_, SHUT_RDWR);
        receiver_thread.join();
    }

private:
    void receiveMessages() {
        char buffer[1024];
        while (is_running_.load(std::memory_order_acquire)) {
            memset(buffer, 0, 1024);
            int bytes_received = recv(sock_, buffer, 1024, 0);
            if (bytes_received <= 0) {
                if (is_running_.load(std::memory_order_acquire)) {
                    std::cout << "\n[Sistema] Desconectado do servidor." << std::endl;
                    is_running_.store(false, std::memory_order_release);
                }
                break;
            }
            std::cout << "\r" << std::string(buffer, bytes_received) << std::endl;
        }
    }

    void sendMessages(const std::string& nickname) {
        std::string line;
        while (is_running_.load(std::memory_order_acquire)) {
            if (!std::getline(std::cin, line)) {
                is_running_.store(false, std::memory_order_release);
                break;
            }
            if (!is_running_.load(std::memory_order_acquire)) break;
            if (line.empty()) continue;
            if (line == "/quit") {
                is_running_.store(false, std::memory_order_release);
                break;
            }

            std::string message = "[" + nickname + "]: " + line;
            if (send(sock_, message.c_str(), message.length(), 0) < 0) {
                TSLOG(LogLevel::ERROR, "Falha ao enviar mensagem");
                is_running_.store(false, std::memory_order_release);
                break;
            }
        }
    }

    int sock_;
    std::atomic<bool> is_running_;
};

int main(int argc, char const *argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <IP do Servidor> <Porta>" << std::endl;
        return 1;
    }
    std::string server_ip = argv[1];
    int port = std::stoi(argv[2]);

    try {
        ChatClient client;
        client.connectToServer(server_ip, port);
        client.run();
    } catch (const std::exception& e) {
        TSLOG(LogLevel::ERROR, std::string("Erro: ") + e.what());
        return 1;
    }
    return 0;
}
#include "lib/include/tslog.hpp"
#include <thread>
#include <vector>
#include <chrono>

// Função que cada thread irá executar
void log_task(int thread_id) {
    for (int i = 0; i < 5; ++i) {
        std::string message = "Mensagem " + std::to_string(i) + " da Thread " + std::to_string(thread_id);
        TSLOG(LogLevel::INFO, message);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

int main() {
    std::cout << "Iniciando teste de logging com múltiplas threads..." << std::endl;

    const int num_threads = 10;
    std::vector<std::thread> threads;

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(log_task, i + 1);
    }

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "Teste de logging finalizado. Verifique a saída no console." << std::endl;
    TSLOG(LogLevel::WARNING, "Este é um teste de warning após as threads.");
    TSLOG(LogLevel::ERROR, "Este é um teste de error para finalizar.");

    return 0;
}
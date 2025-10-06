#ifndef TSLOG_HPP
#define TSLOG_HPP

#include <iostream>
#include <string>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <ostream>

enum class LogLevel { INFO, WARNING, ERROR };

class Logger {
public:
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    // Permite configurar a saída do log (padrão é std::cout)
    void setOutputStream(std::ostream* os);

    void log(LogLevel level, const std::string& message);

private:
    Logger() : output_stream_(&std::cout) {} // Construtor privado

    std::string levelToString(LogLevel level);

    std::mutex log_mutex_;
    std::ostream* output_stream_;
};

#define TSLOG(level, message) Logger::getInstance().log(level, message)

#endif // TSLOG_HPP
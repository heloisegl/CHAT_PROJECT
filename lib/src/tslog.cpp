#include "tslog.hpp"
#include <sstream>

void Logger::setOutputStream(std::ostream* os) {
    std::lock_guard<std::mutex> guard(log_mutex_);
    output_stream_ = (os != nullptr) ? os : &std::cout;
}

void Logger::log(LogLevel level, const std::string& message) {
    // Usa localtime_r para garantir thread-safety ao obter a data/hora
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buffer;
    localtime_r(&time_t_now, &tm_buffer);

    std::ostringstream log_stream;
    log_stream << "[" << std::put_time(&tm_buffer, "%Y-%m-%d %H:%M:%S") << "] "
               << "[" << levelToString(level) << "] "
               << message << std::endl;

    std::lock_guard<std::mutex> guard(log_mutex_);
    if (output_stream_) {
        *output_stream_ << log_stream.str();
    }
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO:    return "INFO   ";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR:   return "ERROR  ";
        default:                return "UNKNOWN";
    }
}
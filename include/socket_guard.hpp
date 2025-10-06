#ifndef SOCKET_GUARD_HPP
#define SOCKET_GUARD_HPP

#include <unistd.h>

// Wrapper RAII para garantir o fechamento automático do socket.
class SocketGuard {
public:
    explicit SocketGuard(int fd) : fd_(fd) {}
    ~SocketGuard() {
        if (fd_ != -1) {
            close(fd_);
        }
    }

    // Desabilita cópia para evitar fechamento duplo do recurso.
    SocketGuard(const SocketGuard&) = delete;
    SocketGuard& operator=(const SocketGuard&) = delete;

private:
    int fd_;
};

#endif // SOCKET_GUARD_HPP
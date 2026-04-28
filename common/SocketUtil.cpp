#include "common/SocketUtil.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace minichat::socketutil {

namespace {

bool fillAddress(const std::string& ip, int port, sockaddr_in& address) {
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(port));
    return inet_pton(AF_INET, ip.c_str(), &address.sin_addr) == 1;
}

} // namespace

int createServerSocket(const std::string& ip, int port, int backlog) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    int reuse = 1;
    if (::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        closeQuietly(fd);
        return -1;
    }

    sockaddr_in address{};
    if (!fillAddress(ip, port, address)) {
        closeQuietly(fd);
        return -1;
    }

    if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        closeQuietly(fd);
        return -1;
    }

    if (::listen(fd, backlog) < 0) {
        closeQuietly(fd);
        return -1;
    }

    return fd;
}

int connectToServer(const std::string& ip, int port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    sockaddr_in address{};
    if (!fillAddress(ip, port, address)) {
        closeQuietly(fd);
        return -1;
    }

    if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        closeQuietly(fd);
        return -1;
    }

    return fd;
}

bool sendAll(int fd, const std::string& data) {
    const char* buffer = data.data();
    std::size_t remaining = data.size();

    while (remaining > 0) {
#ifdef MSG_NOSIGNAL
        const ssize_t sent = ::send(fd, buffer, remaining, MSG_NOSIGNAL);
#else
        const ssize_t sent = ::send(fd, buffer, remaining, 0);
#endif
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (sent == 0) {
            return false;
        }

        buffer += sent;
        remaining -= static_cast<std::size_t>(sent);
    }

    return true;
}

void closeQuietly(int fd) {
    if (fd >= 0) {
        ::close(fd);
    }
}

} // namespace minichat::socketutil

#include "server/ChatServer.h"

#include "common/SocketUtil.h"
#include "server/Logger.h"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <utility>
#include <unistd.h>

namespace minichat {

namespace {

constexpr int kMaxEvents = 64;
constexpr std::size_t kMaxInputBufferSize = 64 * 1024;

void addReadEvent(int epollFd, int fd) {/*设定epoll事件触发响应*/
    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = fd;

    if (::epoll_ctl(epollFd, EPOLL_CTL_ADD, fd, &event) < 0) {
        throw std::runtime_error("epoll_ctl add failed");
    }
}

} // namespace

ChatServer::ChatServer(std::string ip, int port)
    : ip_(std::move(ip)), port_(port), router_(users_) {}

ChatServer::~ChatServer() {/*析构函数 ，关闭客户端fd，再关闭自己的epoll和listend*/
    for (const auto& item : inputBuffers_) {
        socketutil::closeQuietly(item.first);
    }
    socketutil::closeQuietly(listenFd_);
    socketutil::closeQuietly(epollFd_);
}

bool ChatServer::start() {
    listenFd_ = socketutil::createServerSocket(ip_, port_);
    if (listenFd_ < 0) {
        Logger::instance().error("failed to create server socket on " + ip_ + ":" +
                                 std::to_string(port_));
        return false;
    }

    epollFd_ = ::epoll_create1(0);
    if (epollFd_ < 0) {
        Logger::instance().error("epoll_create1 failed");
        return false;
    }

    try {
        addReadEvent(epollFd_, listenFd_);
    } catch (const std::exception& ex) {
        Logger::instance().error(ex.what());
        return false;
    }

    Logger::instance().info("chat server listening on " + ip_ + ":" +
                            std::to_string(port_));
    eventLoop();
    return true;
}

void ChatServer::eventLoop() {
    epoll_event events[kMaxEvents]{};

    while (true) {
        const int ready = ::epoll_wait(epollFd_, events, kMaxEvents, -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            Logger::instance().error(std::string("epoll_wait failed: ") + std::strerror(errno));
            break;
        }

        for (int i = 0; i < ready; ++i) {
            const int fd = events[i].data.fd;
            if (fd == listenFd_) {
                acceptClient();
            } else {
                handleClientMessage(fd);
            }
        }
    }
}

void ChatServer::acceptClient() {
    const int clientFd = ::accept(listenFd_, nullptr, nullptr);
    if (clientFd < 0) {
        Logger::instance().error(std::string("accept failed: ") + std::strerror(errno));
        return;
    }

    try {
        addReadEvent(epollFd_, clientFd);
    } catch (const std::exception& ex) {
        Logger::instance().error(ex.what());
        socketutil::closeQuietly(clientFd);
        return;
    }

    inputBuffers_[clientFd] = {};
    sendSystem(clientFd, "connected; please send LOGIN");
    Logger::instance().info("client connected, fd=" + std::to_string(clientFd));
}

void ChatServer::handleClientMessage(int clientFd) {
    char buffer[4096];
    const ssize_t received = ::recv(clientFd, buffer, sizeof(buffer), 0);

    if (received == 0) {
        removeClient(clientFd);
        return;
    }

    if (received < 0) {
        if (errno == EINTR) {
            return;
        }
        Logger::instance().error(std::string("recv failed: ") + std::strerror(errno));
        removeClient(clientFd);
        return;
    }

    auto& input = inputBuffers_[clientFd];
    input.append(buffer, static_cast<std::size_t>(received));

    if (input.size() > kMaxInputBufferSize) {
        sendSystem(clientFd, "input buffer too large; connection closed");
        removeClient(clientFd);
        return;
    }

    processBuffer(clientFd);
}

void ChatServer::processBuffer(int clientFd) {
    auto it = inputBuffers_.find(clientFd);
    if (it == inputBuffers_.end()) {
        return;
    }

    std::string& input = it->second;
    std::size_t newlinePos = std::string::npos;

    while ((newlinePos = input.find('\n')) != std::string::npos) {
        const std::string line = input.substr(0, newlinePos + 1);
        input.erase(0, newlinePos + 1);

        const auto message = parseLine(line);
        if (!message) {
            sendSystem(clientFd, "invalid protocol line");
            continue;
        }

        const RouteResult result = router_.route(*message, clientFd);
        if (result == RouteResult::CloseConnection) {
            removeClient(clientFd);
            return;
        }
    }
}

void ChatServer::removeClient(int clientFd) {
    const std::string name = users_.getName(clientFd);
    if (!name.empty()) {
        users_.removeUser(clientFd);
        router_.broadcastSystem(name + " left the chat", clientFd);
        Logger::instance().info(name + " disconnected");
    } else {
        Logger::instance().info("client disconnected, fd=" + std::to_string(clientFd));
    }

    ::epoll_ctl(epollFd_, EPOLL_CTL_DEL, clientFd, nullptr);
    inputBuffers_.erase(clientFd);
    socketutil::closeQuietly(clientFd);
}

void ChatServer::sendSystem(int clientFd, const std::string& content) {
    socketutil::sendAll(clientFd, serialize(Message{"SYSTEM", "server", "", content}));
}

} // namespace minichat

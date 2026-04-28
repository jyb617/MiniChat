#pragma once

#include "common/Protocol.h"
#include "server/UserManager.h"

#include <string>

namespace minichat {

enum class RouteResult {
    KeepOpen,
    CloseConnection
};

class MessageRouter {
public:
    explicit MessageRouter(UserManager& users);

    RouteResult route(const Message& message, int senderFd);
    void broadcastSystem(const std::string& content, int exceptFd = -1);

private:
    RouteResult handleLogin(const Message& message, int senderFd);
    void handleGroup(const Message& message, int senderFd);
    void handlePrivate(const Message& message, int senderFd);
    void handleList(int senderFd);

    bool ensureLoggedIn(int fd);
    bool isValidName(const std::string& name) const;
    void sendSystem(int fd, const std::string& content);
    void sendMessage(int fd, const Message& message);
    void broadcast(const Message& message, int exceptFd = -1);

    UserManager& users_;
};

} // namespace minichat

#include "server/MessageRouter.h"

#include "common/SocketUtil.h"
#include "server/Logger.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace minichat {

MessageRouter::MessageRouter(UserManager& users) : users_(users) {}

RouteResult MessageRouter::route(const Message& message, int senderFd) {
    if (message.type == "LOGIN") {
        return handleLogin(message, senderFd);
    }

    if (message.type == "QUIT") {
        sendSystem(senderFd, "bye");
        return RouteResult::CloseConnection;
    }

    if (message.type == "GROUP") {
        handleGroup(message, senderFd);
        return RouteResult::KeepOpen;
    }

    if (message.type == "PRIVATE") {
        handlePrivate(message, senderFd);
        return RouteResult::KeepOpen;
    }

    if (message.type == "LIST") {
        handleList(senderFd);
        return RouteResult::KeepOpen;
    }

    sendSystem(senderFd, "unknown message type: " + message.type);
    return RouteResult::KeepOpen;
}

void MessageRouter::broadcastSystem(const std::string& content, int exceptFd) {
    broadcast(Message{"SYSTEM", "server", "", content}, exceptFd);
}

RouteResult MessageRouter::handleLogin(const Message& message, int senderFd) {
    if (users_.isLoggedIn(senderFd)) {
        sendSystem(senderFd, "you are already logged in as " + users_.getName(senderFd));
        return RouteResult::KeepOpen;
    }

    const std::string name = !message.content.empty() ? message.content : message.from;
    if (!isValidName(name)) {
        sendSystem(senderFd, "invalid nickname; use 1-32 letters, digits, '_' or '-'");
        return RouteResult::KeepOpen;
    }

    if (users_.hasName(name)) {
        sendSystem(senderFd, "nickname already exists: " + name);
        return RouteResult::KeepOpen;
    }

    if (!users_.addUser(senderFd, name)) {
        sendSystem(senderFd, "login failed");
        return RouteResult::KeepOpen;
    }

    sendSystem(senderFd, "welcome, " + name);
    broadcastSystem(name + " joined the chat", senderFd);
    Logger::instance().info(name + " logged in");
    return RouteResult::KeepOpen;
}

void MessageRouter::handleGroup(const Message& message, int senderFd) {
    if (!ensureLoggedIn(senderFd)) {
        return;
    }

    const std::string sender = users_.getName(senderFd);
    broadcast(Message{"GROUP", sender, "", message.content});
}

void MessageRouter::handlePrivate(const Message& message, int senderFd) {
    if (!ensureLoggedIn(senderFd)) {
        return;
    }

    const std::string sender = users_.getName(senderFd);
    const int targetFd = users_.getFdByName(message.to);
    if (targetFd < 0) {
        sendSystem(senderFd, "user not online: " + message.to);
        return;
    }

    const Message privateMessage{"PRIVATE", sender, message.to, message.content};
    sendMessage(targetFd, privateMessage);

    if (targetFd != senderFd) {
        sendMessage(senderFd, privateMessage);
    }
}

void MessageRouter::handleList(int senderFd) {
    if (!ensureLoggedIn(senderFd)) {
        return;
    }

    const auto users = users_.listUsers();
    std::ostringstream oss;
    oss << "online users(" << users.size() << "): ";
    for (std::size_t i = 0; i < users.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        oss << users[i];
    }

    sendSystem(senderFd, oss.str());
}

bool MessageRouter::ensureLoggedIn(int fd) {
    if (users_.isLoggedIn(fd)) {
        return true;
    }

    sendSystem(fd, "please login first");
    return false;
}

bool MessageRouter::isValidName(const std::string& name) const {
    if (name.empty() || name.size() > 32) {
        return false;
    }

    return std::all_of(name.begin(), name.end(), [](unsigned char ch) {
        return std::isalnum(ch) || ch == '_' || ch == '-';
    });
}

void MessageRouter::sendSystem(int fd, const std::string& content) {
    sendMessage(fd, Message{"SYSTEM", "server", "", content});
}

void MessageRouter::sendMessage(int fd, const Message& message) {
    if (!socketutil::sendAll(fd, serialize(message))) {
        Logger::instance().error("failed to send message to fd " + std::to_string(fd));
    }
}

void MessageRouter::broadcast(const Message& message, int exceptFd) {
    for (const auto& name : users_.listUsers()) {
        const int fd = users_.getFdByName(name);
        if (fd >= 0 && fd != exceptFd) {
            sendMessage(fd, message);
        }
    }
}

} // namespace minichat

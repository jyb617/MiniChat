#include "client/ChatClient.h"

#include "common/SocketUtil.h"

#include <cerrno>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <thread>
#include <utility>
#include <unistd.h>

namespace minichat {

namespace {

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() &&
           text.compare(0, prefix.size(), prefix) == 0;
}

std::string trimLeft(std::string value) {
    const auto pos = value.find_first_not_of(' ');
    if (pos == std::string::npos) {
        return {};
    }
    return value.substr(pos);
}

} // namespace

ChatClient::ChatClient(std::string ip, int port)
    : ip_(std::move(ip)), port_(port) {}

ChatClient::~ChatClient() {
    if (fd_ >= 0) {
        socketutil::closeQuietly(fd_);
    }
}

bool ChatClient::start() {
    if (!connect()) {
        return false;
    }

    if (!login()) {
        return false;
    }
    running_ = true;

    std::thread receiver(&ChatClient::receiveLoop, this);
    printHelp();
    inputLoop();

    running_ = false;
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_RDWR);
    }

    if (receiver.joinable()) {
        receiver.join();
    }

    return true;
}

bool ChatClient::connect() {
    fd_ = socketutil::connectToServer(ip_, port_);
    if (fd_ < 0) {
        std::cerr << "Failed to connect to " << ip_ << ":" << port_ << "\n";
        return false;
    }

    std::cout << "Connected to " << ip_ << ":" << port_ << "\n";
    return true;
}

bool ChatClient::login() {
    while (nickname_.empty()) {
        std::cout << "Nickname: ";
        if (!std::getline(std::cin, nickname_)) {
            std::cerr << "No nickname provided\n";
            return false;
        }
    }

    sendMessage(Message{"LOGIN", nickname_, "", nickname_});
    return true;
}

void ChatClient::inputLoop() {
    std::string line;
    while (running_ && std::getline(std::cin, line)) {
        if (line.empty()) {
            continue;
        }

        if (line == "/help") {
            printHelp();
            continue;
        }

        if (line == "/list") {
            sendList();
            continue;
        }

        if (line == "/quit") {
            sendQuit();
            break;
        }

        if (startsWith(line, "/all ")) {
            sendGroup(trimLeft(line.substr(5)));
            continue;
        }

        if (startsWith(line, "/to ")) {
            const std::string rest = trimLeft(line.substr(4));
            const auto space = rest.find(' ');
            if (space == std::string::npos) {
                std::cout << "Usage: /to <nickname> <message>\n";
                continue;
            }

            const std::string target = rest.substr(0, space);
            const std::string content = trimLeft(rest.substr(space + 1));
            if (content.empty()) {
                std::cout << "Usage: /to <nickname> <message>\n";
                continue;
            }

            sendPrivate(target, content);
            continue;
        }

        if (startsWith(line, "/")) {
            std::cout << "Unknown command. Type /help\n";
            continue;
        }

        sendGroup(line);
    }

    if (running_) {
        sendQuit();
    }
}

void ChatClient::receiveLoop() {
    std::string input;
    char buffer[4096];

    while (running_) {
        const ssize_t received = ::recv(fd_, buffer, sizeof(buffer), 0);
        if (received == 0) {
            std::cout << "\nDisconnected by server\n";
            running_ = false;
            return;
        }

        if (received < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (running_) {
                std::cerr << "\nrecv failed: " << std::strerror(errno) << "\n";
            }
            running_ = false;
            return;
        }

        input.append(buffer, static_cast<std::size_t>(received));
        processReceiveBuffer(input);
    }
}

void ChatClient::processReceiveBuffer(std::string& input) {
    std::size_t newlinePos = std::string::npos;
    while ((newlinePos = input.find('\n')) != std::string::npos) {
        const std::string line = input.substr(0, newlinePos + 1);
        input.erase(0, newlinePos + 1);

        const auto message = parseLine(line);
        if (!message) {
            std::cout << "[system] invalid message from server\n";
            continue;
        }

        printMessage(*message);
    }
}

void ChatClient::sendMessage(const Message& message) {
    if (!socketutil::sendAll(fd_, serialize(message))) {
        std::cerr << "send failed\n";
        running_ = false;
    }
}

void ChatClient::sendGroup(const std::string& content) {
    if (!content.empty()) {
        sendMessage(Message{"GROUP", nickname_, "", content});
    }
}

void ChatClient::sendPrivate(const std::string& target, const std::string& content) {
    sendMessage(Message{"PRIVATE", nickname_, target, content});
}

void ChatClient::sendList() {
    sendMessage(Message{"LIST", nickname_, "", ""});
}

void ChatClient::sendQuit() {
    sendMessage(Message{"QUIT", nickname_, "", ""});
}

void ChatClient::printHelp() const {
    std::cout << "\nCommands:\n"
              << "  /help                  show help\n"
              << "  /list                  list online users\n"
              << "  /all <message>         send group message\n"
              << "  /to <user> <message>   send private message\n"
              << "  /quit                  quit\n"
              << "Plain text is sent as a group message.\n\n";
}

void ChatClient::printMessage(const Message& message) const {
    if (message.type == "SYSTEM") {
        std::cout << "[system] " << message.content << "\n";
    } else if (message.type == "GROUP") {
        std::cout << "[" << message.from << "] " << message.content << "\n";
    } else if (message.type == "PRIVATE") {
        std::cout << "[private] " << message.from << " -> "
                  << message.to << ": " << message.content << "\n";
    } else {
        std::cout << "[" << message.type << "] "
                  << message.from << ": " << message.content << "\n";
    }
}

} // namespace minichat

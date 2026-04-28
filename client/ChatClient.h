#pragma once

#include "common/Protocol.h"

#include <atomic>
#include <string>

namespace minichat {

class ChatClient {
public:
    ChatClient(std::string ip, int port);
    ~ChatClient();

    bool start();

private:
    bool connect();
    bool login();
    void inputLoop();
    void receiveLoop();
    void processReceiveBuffer(std::string& input);

    void sendMessage(const Message& message);
    void sendGroup(const std::string& content);
    void sendPrivate(const std::string& target, const std::string& content);
    void sendList();
    void sendQuit();

    void printHelp() const;
    void printMessage(const Message& message) const;

    std::string ip_;
    int port_;
    int fd_{-1};
    std::string nickname_;
    std::atomic_bool running_{false};
};

} // namespace minichat

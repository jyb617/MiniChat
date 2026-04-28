#pragma once

#include "server/MessageRouter.h"
#include "server/UserManager.h"

#include <string>
#include <unordered_map>

namespace minichat {

class ChatServer {
public:
    ChatServer(std::string ip, int port);
    ~ChatServer();

    bool start();

private:
    void eventLoop();
    void acceptClient();
    void handleClientMessage(int clientFd);
    void processBuffer(int clientFd);
    void removeClient(int clientFd);
    void sendSystem(int clientFd, const std::string& content);

    std::string ip_;
    int port_;
    int listenFd_{-1};
    int epollFd_{-1};

    UserManager users_;
    MessageRouter router_;
    std::unordered_map<int, std::string> inputBuffers_;
};

} // namespace minichat

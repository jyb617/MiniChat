#include "server/ChatServer.h"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <ip> <port>\n";
        return EXIT_FAILURE;
    }

    const std::string ip = argv[1];
    const int port = std::stoi(argv[2]);

    minichat::ChatServer server(ip, port);
    return server.start() ? EXIT_SUCCESS : EXIT_FAILURE;
}

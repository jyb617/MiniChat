#include "client/ChatClient.h"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <server_ip> <port>\n";
        return EXIT_FAILURE;
    }

    const std::string ip = argv[1];
    const int port = std::stoi(argv[2]);

    minichat::ChatClient client(ip, port);
    return client.start() ? EXIT_SUCCESS : EXIT_FAILURE;
}

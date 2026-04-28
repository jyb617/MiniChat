#pragma once

#include <string>

namespace minichat::socketutil {

int createServerSocket(const std::string& ip, int port, int backlog = 128);
int connectToServer(const std::string& ip, int port);
bool sendAll(int fd, const std::string& data);
void closeQuietly(int fd);

} // namespace minichat::socketutil

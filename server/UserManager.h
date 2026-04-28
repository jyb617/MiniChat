#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace minichat {

class UserManager {
public:
    bool addUser(int fd, const std::string& name);
    void removeUser(int fd);

    bool isLoggedIn(int fd) const;
    bool hasName(const std::string& name) const;

    std::string getName(int fd) const;
    int getFdByName(const std::string& name) const;
    std::vector<std::string> listUsers() const;

private:
    std::unordered_map<int, std::string> fdToName_;
    std::unordered_map<std::string, int> nameToFd_;
};

} // namespace minichat

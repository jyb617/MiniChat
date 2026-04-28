#include "server/UserManager.h"

namespace minichat {

bool UserManager::addUser(int fd, const std::string& name) {
    if (fdToName_.count(fd) > 0 || nameToFd_.count(name) > 0) {
        return false;
    }

    fdToName_[fd] = name;
    nameToFd_[name] = fd;
    return true;
}

void UserManager::removeUser(int fd) {
    const auto it = fdToName_.find(fd);
    if (it == fdToName_.end()) {
        return;
    }

    nameToFd_.erase(it->second);
    fdToName_.erase(it);
}

bool UserManager::isLoggedIn(int fd) const {
    return fdToName_.count(fd) > 0;
}

bool UserManager::hasName(const std::string& name) const {
    return nameToFd_.count(name) > 0;
}

std::string UserManager::getName(int fd) const {
    const auto it = fdToName_.find(fd);
    if (it == fdToName_.end()) {
        return {};
    }
    return it->second;
}

int UserManager::getFdByName(const std::string& name) const {
    const auto it = nameToFd_.find(name);
    if (it == nameToFd_.end()) {
        return -1;
    }
    return it->second;
}

std::vector<std::string> UserManager::listUsers() const {
    std::vector<std::string> users;
    users.reserve(fdToName_.size());

    for (const auto& item : fdToName_) {
        users.push_back(item.second);
    }

    return users;
}

} // namespace minichat

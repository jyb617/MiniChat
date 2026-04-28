#include "common/Protocol.h"

#include <algorithm>

namespace minichat {

namespace {

std::string sanitizeField(std::string value) {
    std::replace(value.begin(), value.end(), '|', ' ');
    std::replace(value.begin(), value.end(), '\n', ' ');
    std::replace(value.begin(), value.end(), '\r', ' ');
    return value;
}

std::string sanitizeContent(std::string value) {
    std::replace(value.begin(), value.end(), '\n', ' ');
    std::replace(value.begin(), value.end(), '\r', ' ');
    return value;
}

} // namespace

std::string serialize(const Message& message) {
    return sanitizeField(message.type) + "|" +
           sanitizeField(message.from) + "|" +
           sanitizeField(message.to) + "|" +
           sanitizeContent(message.content) + "\n";
}

std::optional<Message> parseLine(const std::string& rawLine) {
    const std::string line = stripLineEnding(rawLine);
    const auto p1 = line.find('|');
    if (p1 == std::string::npos) {
        return std::nullopt;
    }

    const auto p2 = line.find('|', p1 + 1);
    if (p2 == std::string::npos) {
        return std::nullopt;
    }

    const auto p3 = line.find('|', p2 + 1);
    if (p3 == std::string::npos) {
        return std::nullopt;
    }

    Message message;
    message.type = line.substr(0, p1);
    message.from = line.substr(p1 + 1, p2 - p1 - 1);
    message.to = line.substr(p2 + 1, p3 - p2 - 1);
    message.content = line.substr(p3 + 1);
    return message;
}

std::string stripLineEnding(std::string line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.pop_back();
    }
    return line;
}

} // namespace minichat

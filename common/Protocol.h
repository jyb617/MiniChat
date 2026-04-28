#pragma once

#include <optional>
#include <string>

namespace minichat {

struct Message {
    std::string type;
    std::string from;
    std::string to;
    std::string content;
};

std::string serialize(const Message& message);
std::optional<Message> parseLine(const std::string& line);
std::string stripLineEnding(std::string line);

} // namespace minichat

#pragma once

#include <string>

namespace minichat {

class Logger {
public:
    static Logger& instance();

    void info(const std::string& message);
    void error(const std::string& message);

private:
    Logger() = default;

    void write(const std::string& level, const std::string& message);
};

} // namespace minichat

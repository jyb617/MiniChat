#include "server/Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace minichat {

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::info(const std::string& message) {
    write("INFO", message);
}

void Logger::error(const std::string& message) {
    write("ERROR", message);
}

void Logger::write(const std::string& level, const std::string& message) {
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);

    std::tm localTime{};
    localtime_r(&nowTime, &localTime);

    std::ostringstream oss;
    oss << std::put_time(&localTime, "%F %T");

    std::cout << "[" << oss.str() << "] [" << level << "] "
              << message << std::endl;
}

} // namespace minichat

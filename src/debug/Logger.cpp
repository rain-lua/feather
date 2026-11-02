
#include "Logger.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <unistd.h>

#define CLR_RESET  "\033[0m"
#define CLR_WHITE  "\033[37m"
#define CLR_GREEN  "\033[32m"
#define CLR_YELLOW "\033[33m"
#define CLR_RED    "\033[31m"
#define CLR_CRIT   "\033[1;38;5;88m"

bool Logger::useColor() {
    return isatty(STDOUT_FILENO);
}

const char* Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:
            return "DEBUG";
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARN:
            return "WARN";
        case LogLevel::ERROR:
            return "ERROR";
        case LogLevel::CRITICAL:
            return "CRITICAL";
        default:
            return "UNKNOWN";
    }
}

const char* Logger::levelToColor(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:
            return CLR_GREEN;
        case LogLevel::WARN:
            return CLR_YELLOW;
        case LogLevel::ERROR:
            return CLR_RED;
        case LogLevel::CRITICAL:
            return CLR_CRIT;
        default:
            return CLR_WHITE;
    }
}

void Logger::logMessage(LogLevel level, const char* fmt, va_list args) {
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), fmt, args);

    const bool        isError    = level == LogLevel::ERROR || level == LogLevel::CRITICAL;

    std::ostream&     out        = isError ? std::cerr : std::cout;

    const bool        color      = isatty(isError ? STDERR_FILENO : STDOUT_FILENO);

    const char*       levelColor = color ? levelToColor(level) : "";
    const char*       reset      = color ? CLR_RESET : "";

    const auto        now        = std::chrono::system_clock::now();

    const auto        ms         = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    const std::time_t time       = std::chrono::system_clock::to_time_t(now);

    std::tm           tmBuf{};
    localtime_r(&time, &tmBuf);

    out << (color ? CLR_WHITE : "") << '[' << std::put_time(&tmBuf, "%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << ms.count() << "] " << reset;
    out << levelColor << '[' << levelToString(level) << ']' << reset << ' ';

    out << buffer << '\n';
}

void Logger::log(LogLevel level, const char* fmt, ...) {
    va_list args;

    va_start(args, fmt);
    logMessage(level, fmt, args);
    va_end(args);
}
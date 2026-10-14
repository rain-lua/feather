#include "Logger.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <unistd.h>

#define CLR_RESET    "\033[0m"

#define CLR_TIMER    "\033[37m"

#define CLR_DEBUG    "\033[34m"
#define CLR_INFO     "\033[32m"
#define CLR_WARN     "\033[33m"
#define CLR_ERROR    "\033[31m"
#define CLR_CRITICAL "\033[1;31m"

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
            return CLR_DEBUG;
        case LogLevel::INFO:
            return CLR_INFO;
        case LogLevel::WARN:
            return CLR_WARN;
        case LogLevel::ERROR:
            return CLR_ERROR;
        case LogLevel::CRITICAL:
            return CLR_CRITICAL;
        default:
            return CLR_RESET;
    }
}

void Logger::verboseLogMessage(LogLevel level, const char* fmt, va_list args) {
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), fmt, args);

    const char*                           levelColor = useColor() ? levelToColor(level) : "";
    const char*                           timerColor = useColor() ? CLR_TIMER : "";
    const char*                           reset      = useColor() ? CLR_RESET : "";

    std::chrono::system_clock::time_point now        = std::chrono::system_clock::now();
    std::chrono::milliseconds             ms         = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    std::time_t                           inTimeT    = std::chrono::system_clock::to_time_t(now);

    std::tm                               tmBuf;
    localtime_r(&inTimeT, &tmBuf);

    std::ostream& out = (level == LogLevel::ERROR || level == LogLevel::CRITICAL) ? std::cerr : std::cout;

    if (useColor()) {
        out << timerColor;
    }

    out << '[' << std::put_time(&tmBuf, "%H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << ms.count() << ']';

    if (useColor()) {
        out << reset;
    }

    if (useColor()) {
        out << ' ' << levelColor << '[' << levelToString(level) << ']' << reset << ' ';
    } else {
        out << " [" << levelToString(level) << "] ";
    }

    out << buffer << std::endl;
}

void Logger::log(LogLevel level, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    verboseLogMessage(level, fmt, args);
    va_end(args);
}
#pragma once

#include <cstdarg>

enum class LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR,
    CRITICAL
};

class Logger {
  public:
    static void        log(LogLevel level, const char* fmt, ...);
    static void        logMessage(LogLevel level, const char* fmt, va_list args);

    static bool        useColor();

    static const char* levelToString(LogLevel level);
    static const char* levelToColor(LogLevel level);
};
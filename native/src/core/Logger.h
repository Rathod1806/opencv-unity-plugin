#pragma once
#include <string>

enum class LogLevel : int
{
    Info    = 0,
    Warning = 1,
    Error   = 2
};

using LogCallback = void(*)(int level, const char* message);

class Logger
{
public:
    static void RegisterCallback(LogCallback callback);
    static void UnregisterCallback();
    static void Log(LogLevel level, const std::string& message);
private:
    static LogCallback callback_;
};

#define CVLog(level, msg) \
    Logger::Log(level, std::string("[") + __FUNCTION__ + "] " + (msg))

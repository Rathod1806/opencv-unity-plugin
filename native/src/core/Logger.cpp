#include "Logger.h"
#include <iostream>

LogCallback Logger::callback_ = nullptr;

void Logger::RegisterCallback(LogCallback callback)
{
    callback_ = callback;
}

void Logger::UnregisterCallback()
{
    callback_ = nullptr;
}

void Logger::Log(LogLevel level, const std::string& message)
{
    if (callback_)
    {
        callback_(static_cast<int>(level), message.c_str());
    }
    else
    {
        switch (level)
        {
            case LogLevel::Warning: std::cout << "[WARNING] " << message << "\n"; break;
            case LogLevel::Error:   std::cerr << "[ERROR] "   << message << "\n"; break;
            default:                std::cout << "[INFO] "    << message << "\n"; break;
        }
    }
}

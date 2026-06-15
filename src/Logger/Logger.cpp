#include "Logger.hpp"

LogLevel      Logger::current_level_ = INFO_LEVEL;
std::ostream* Logger::os_ptr_        = &std::cerr;
int           Logger::indent_level_  = 0;

Logger::LogStream Logger::debug() { return LogStream(*os_ptr_, "DEBUG", current_level_ <= DEBUG_LEVEL); }

Logger::LogStream Logger::info() { return LogStream(*os_ptr_, "INFO", current_level_ <= INFO_LEVEL); }

Logger::LogStream Logger::warn() { return LogStream(*os_ptr_, "WARNING", current_level_ <= WARNING_LEVEL); }

Logger::LogStream Logger::error() { return LogStream(*os_ptr_, "ERROR", current_level_ <= ERROR_LEVEL); }

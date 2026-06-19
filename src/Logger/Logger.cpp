#include "Logger.hpp"
Logger::Level Logger::current_level = INFO_LEVEL;
std::ostream* Logger::os_ptr        = &std::cerr;
int           Logger::Indent::level = 0;

Logger::Stream Logger::debug() { return Stream(*os_ptr, "DEBUG", current_level <= DEBUG_LEVEL); }
Logger::Stream Logger::info() { return Stream(*os_ptr, "INFO", current_level <= INFO_LEVEL); }
Logger::Stream Logger::warn() { return Stream(*os_ptr, "WARNING", current_level <= WARNING_LEVEL); }
Logger::Stream Logger::error() { return Stream(*os_ptr, "ERROR", current_level <= ERROR_LEVEL); }

#ifndef LOGGER_HPP_
#define LOGGER_HPP_

#include <iostream>
#include <vector>

#include "utils.hpp"

enum LogLevel
{
	DEBUG_LEVEL,
	INFO_LEVEL,
	WARNING_LEVEL,
	ERROR_LEVEL,
	OFF_LEVEL
};

class Logger
{
	public:
	class Indent
	{
		public:
		Indent() { ++indent_level_; }
		~Indent()
		{
			if (indent_level_ > 0) --indent_level_;
		}
	};

	class LogStream
	{
		public:
		LogStream(std::ostream& os, const char* level, bool active)
			: os_(os), active_(active)
		{
			if (!active_) return;
			os_ << "[" << level << "] ";
			os_ << std::string(indent_level_ * 2, ' ');
		}
		~LogStream()
		{
			if (!active_) return;
			os_ << std::endl;
		}
		template <typename T>
		LogStream& operator<<(const T& msg)
		{
			if (!active_) return (*this);
			os_ << msg;
			return (*this);
		}

		private:
		std::ostream& os_;
		bool active_;
	};
	static LogStream debug();
	static LogStream info();
	static LogStream warn();
	static LogStream error();
	static void set_level(LogLevel level) { current_level_ = level; }
	static void set_output_stream(std::ostream& os) { os_ptr_ = &os; }

	private:
	static LogLevel current_level_;
	static std::ostream* os_ptr_;
	static int indent_level_;
};

#endif

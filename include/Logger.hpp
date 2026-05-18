#ifndef LOGGER_HPP_
# define LOGGER_HPP_

# include <iostream>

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
		class LogStream
		{
			public:
				LogStream(std::ostream& os, const char* level, bool active)
				: os_(os), active_(active)
				{
					if (!active_) return ;
					os_ << "[" << level << "] ";
				}
				~LogStream()
				{
					if (!active_) return ;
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
		static LogStream	debug();
		static LogStream	info();
		static LogStream	warn();
		static LogStream	error();
		static void	set_level(LogLevel level) { current_level_ = level; }
		static void	set_output_stream(std::ostream& os) { os_ptr_ = &os; }
	private:
		static LogLevel			current_level_;
		static std::ostream*	os_ptr_;
};

#endif

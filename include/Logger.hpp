#ifndef LOGGER_HPP
#define LOGGER_HPP
#include <iostream>

class Logger
{
public:
	enum Level
	{
		DEBUG_LEVEL,
		INFO_LEVEL,
		WARNING_LEVEL,
		ERROR_LEVEL,
		OFF_LEVEL
	};
	class Indent
	{
	public:
		Indent() { ++level; }
		~Indent()
		{
			if (level > 0) --level;
		}
		static int get_level() { return level; }

	private:
		static int level;
	};
	class Stream
	{
	public:
		Stream(std::ostream& os, const char* level, bool active) : os_(os), active_(active)
		{
			if (!active_) return;
			os_ << "[" << level << "] ";
			os_ << std::string(Indent::get_level() * 2, ' ');
		}
		~Stream()
		{
			if (!active_) return;
			os_ << std::endl;
		}
		template <typename T>
		Stream& operator<<(const T& msg)
		{
			if (!active_) return (*this);
			os_ << msg;
			return (*this);
		}

	private:
		std::ostream& os_;
		bool          active_;
	};
	static Stream debug();
	static Stream info();
	static Stream warn();
	static Stream error();
	static void   set_level(Level level) { current_level = level; }
	static void   set_output_stream(std::ostream& os) { os_ptr = &os; }

private:
	static Level         current_level;
	static std::ostream* os_ptr;
};
#endif

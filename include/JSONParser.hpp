#ifndef PARSER_HPP_
# define PARSER_HPP_

# include "JSONValue.hpp"
# include <string>
# include <cstring>
# include <cctype>
# include <sstream>
# include <map>
# include <algorithm>
# include <vector>

typedef std::string::const_iterator	Iter;

class IParser
{
	public:
		IParser(void) {}
		virtual ~IParser() {}
		virtual IJSONValue*	operator()(Iter& cur, const Iter& end) const = 0;
	private:
		IParser(const IParser&);
		IParser&	operator=(const IParser&) const;
};

class NullParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
};

class BooleanParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
};


class StringParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
};

class NumberParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
};

class ArrayParser: public IParser
{
	public:
		inline ArrayParser(const IParser* vp): valueP(vp) {}
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
	private:
		void	cleanup(std::vector<IJSONValue*>& v) const;
		const	IParser*	valueP;
};


class ObjectParser: public IParser
{
	public:
		ObjectParser(const StringParser* sp, const IParser* vp): stringP(sp), valueP(vp) {}
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
	private:
		void cleanup(std::map<std::string, IJSONValue*>& m) const
		{
			for (std::map<std::string, IJSONValue*>::iterator it = m.begin(); it != m.end(); ++it)
			{
				delete it->second;
			}
			m.clear();
		}
		const StringParser*	stringP;
		const IParser*		valueP;
};

class ValueParser: public IParser
{
	public:
		ValueParser(void);
		~ValueParser()
		{
			delete nullP;
			delete boolP;
			delete stringP;
			delete numP;
			delete arrayP;
			delete objectP;
		}
		IJSONValue*	operator()(Iter& cur, const Iter& end) const;
	private:
		IParser*	nullP;
		IParser*	boolP;
		IParser*	stringP;
		IParser*	numP;
		IParser*	arrayP;
		IParser*	objectP;
};

class JSONParser: public ValueParser
{
	public:
		using ValueParser::operator();
		IJSONValue*	operator()(const std::string& input);
		IJSONValue*	operator()(std::istream& is);
};

#endif

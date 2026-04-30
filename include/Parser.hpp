#ifndef PARSER_HPP_
# define PARSER_HPP_

# include "JsonValue.hpp"
# include <string>
# include <cstring>
# include <cctype>
# include <sstream>

typedef std::string::const_iterator	Iter;

class IParser
{
	public:
		IParser(void) {}
		virtual ~IParser() {}
		virtual IJsonValue*	operator()(Iter& cur, const Iter& end) const = 0;
	private:
		IParser(const IParser&);
		IParser&	operator=(const IParser&) const;
};

namespace {
	void	skipWS(Iter& cur, const Iter& end)
	{
		while (cur != end && std::isspace(static_cast<unsigned char>(*cur)))
			++cur;
	}
	bool	expect(Iter& cur, const Iter& end, const std::string& target)
	{
		if (static_cast<size_t>(end - cur) < target.length())
			return (false);
		if (std::equal(target.begin(), target.end(), cur))
		{
			cur += target.length();
			return (true);
		}
		return (false);
	}
}

class NullParser: public IParser
{
	public:
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			if (expect(cur, end, "null"))
				return (new JsonNull());
			throw std::runtime_error("syntax error: expected 'null'");
		}
};

class BooleanParser: public IParser
{
	public:
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			if (expect(cur, end, "true"))
				return (new JsonBoolean(true));
			if (expect(cur, end, "false"))
				return (new JsonBoolean(false));
			throw std::runtime_error("syntax error: expected 'true' or 'false'");
		}
};

#include <algorithm>
class StringParser: public IParser
{
	public:
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "\"");
			Iter closing_quote = std::find(cur, end, '"');
			if (closing_quote == end)
				throw std::runtime_error("syntax error: unclosed double quote");
			std::string content(cur, closing_quote);
			cur = closing_quote + 1;
			return new JsonString(content);
		}
};

class NumberParser: public IParser
{
	public:
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			Iter num_end = cur;
			while (num_end != end && (isdigit(*num_end) || strchr("-eE.", *num_end)))
				++num_end;
			std::string	s(cur, num_end);
			char	*endp;
			double	value = std::strtod(s.c_str(), &endp);
			size_t consumed = endp - s.c_str();
			if (consumed != s.size())
				throw std::runtime_error("syntax error: invalid format number");
			cur += consumed;
			return new JsonNumber(value);
		}
};

#include <vector>
class ArrayParser: public IParser
{
	public:
		ArrayParser(const IParser* vp): valueP(vp) {}
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "[");
			if (expect(cur, end, "]"))
				return (new JsonArray);
			std::vector<IJsonValue*>	elements;
			while (cur != end)
			{
				try
				{
					IJsonValue* val = (*valueP)(cur, end);
					elements.push_back(val);
				}
				catch (std::runtime_error& e)
				{
					cleanup(elements);
					throw ;
				}
				skipWS(cur, end);
				if (expect(cur, end, ","))
					continue ;
				if (expect(cur, end, "]"))
					break ;
				throw std::runtime_error("syntax error: expected ','");
			}
			return new JsonArray(elements);
		}
	private:
		void cleanup(std::vector<IJsonValue*>& v) const
		{
			for (std::vector<IJsonValue*>::iterator it = v.begin(); it != v.end(); ++it)
				delete *it;
			v.clear();
		}
		const IParser*	valueP;
};

#include <map>
class ObjectParser: public IParser
{
	public:
		ObjectParser(const StringParser* sp, const IParser* vp): stringP(sp), valueP(vp) {}
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "{");
			if (expect(cur, end, "}"))
				return (new JsonObject);
			std::map<JsonString*, IJsonValue*>	members;
			while (cur != end)
			{
				try
				{
					JsonString*	key = dynamic_cast<JsonString*>((*stringP)(cur, end));
					if (!expect(cur, end, ":"))
					{
						delete (key);
						throw std::runtime_error("syntax error: expected ':'");
					}
					IJsonValue* val = (*valueP)(cur, end);
					members[key] = val;
				}
				catch (std::runtime_error& e)
				{
					cleanup(members);
					throw ;
				}
				skipWS(cur, end);
				if (expect(cur, end, ","))
					continue ;
				if (expect(cur, end, "}"))
					break ;
				throw std::runtime_error("syntax error: expected ','");
			}
			return new JsonObject(members);
		}
	private:
		void cleanup(std::map<JsonString*, IJsonValue*>& m) const
		{
			for (std::map<JsonString*, IJsonValue*>::iterator it = m.begin(); it != m.end(); ++it)
			{
				delete it->first;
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
		ValueParser(void)
		{
			nullP = new NullParser;
			boolP = new BooleanParser;
			stringP = new StringParser;
			numP = new NumberParser;
			arrayP = new ArrayParser(this);
			objectP = new ObjectParser(dynamic_cast<StringParser*>(stringP), this);
		}
		~ValueParser()
		{
			delete nullP;
			delete boolP;
			delete stringP;
			delete numP;
			delete arrayP;
			delete objectP;
		}
		IJsonValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			if (*cur == 'n')
				return ((*nullP)(cur, end));
			if (*cur == 't' || *cur == 'f')
				return ((*boolP)(cur, end));
			if (*cur == '"')
				return ((*stringP)(cur, end));
			if (std::isdigit(*cur) || *cur == '-')
				return ((*numP)(cur, end));
			if (*cur == '[')
				return (*arrayP)(cur, end);
			if (*cur == '{')
				return (*objectP)(cur, end);
			throw std::runtime_error("syntax error: unexpected token");
		}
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
		IJsonValue*	operator()(const std::string& input)
		{
			Iter	start = input.begin();
			return (this->operator()(start, input.end()));
		}
		IJsonValue*	operator()(std::istream& is)
		{
			std::stringstream ss;
			ss << is.rdbuf();
			std::string input = ss.str();
			return (this->operator()(input));
		}
};

#endif

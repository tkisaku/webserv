#ifndef PARSER_HPP_
# define PARSER_HPP_

# include "JSONValue.hpp"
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
		virtual IJSONValue*	operator()(Iter& cur, const Iter& end) const = 0;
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
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			if (expect(cur, end, "null"))
				return (new JSONNull());
			throw std::runtime_error("syntax error: expected 'null'");
		}
};

class BooleanParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			if (expect(cur, end, "true"))
				return (new JSONBoolean(true));
			if (expect(cur, end, "false"))
				return (new JSONBoolean(false));
			throw std::runtime_error("syntax error: expected 'true' or 'false'");
		}
};

#include <algorithm>
class StringParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "\"");
			Iter closing_quote = std::find(cur, end, '"');
			if (closing_quote == end)
				throw std::runtime_error("syntax error: unclosed double quote");
			std::string content(cur, closing_quote);
			cur = closing_quote + 1;
			return (new JSONString(content));
		}
};

class NumberParser: public IParser
{
	public:
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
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
			return (new JSONNumber(value));
		}
};

#include <vector>
class ArrayParser: public IParser
{
	public:
		ArrayParser(const IParser* vp): valueP(vp) {}
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "[");
			if (expect(cur, end, "]"))
				return (new JSONArray());
			std::vector<IJSONValue*>	*elements = new std::vector<IJSONValue*>;
			while (cur != end)
			{
				try
				{
					IJSONValue* val = (*valueP)(cur, end);
					elements->push_back(val);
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
			return (new JSONArray(elements));
		}
	private:
		void cleanup(std::vector<IJSONValue*>* v) const
		{
			for (std::vector<IJSONValue*>::iterator it = v->begin(); it != v->end(); ++it)
				delete *it;
			v->clear();
			delete v;
		}
		const IParser*	valueP;
};

#include <map>
class ObjectParser: public IParser
{
	public:
		ObjectParser(const StringParser* sp, const IParser* vp): stringP(sp), valueP(vp) {}
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
			skipWS(cur, end);
			expect(cur, end, "{");
			if (expect(cur, end, "}"))
				return (new JSONObject);
			std::map<std::string, IJSONValue*>	*members = new std::map<std::string, IJSONValue*>;
			while (cur != end)
			{
				JSONString*	key = 0;
				try
				{
					key = dynamic_cast<JSONString*>((*stringP)(cur, end));
					if (!expect(cur, end, ":"))
					{
						throw std::runtime_error("syntax error: expected ':'");
					}
					IJSONValue* val = (*valueP)(cur, end);
					(*members)[key->data()] = val;
					delete (key);
				}
				catch (std::runtime_error& e)
				{
					delete (key);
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
			return (new JSONObject(members));
		}
	private:
		void cleanup(std::map<std::string, IJSONValue*>* m) const
		{
			for (std::map<std::string, IJSONValue*>::iterator it = m->begin(); it != m->end(); ++it)
			{
				delete it->second;
			}
			m->clear();
			delete m;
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
		IJSONValue*	operator()(Iter& cur, const Iter& end) const {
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
		IJSONValue*	operator()(const std::string& input)
		{
			Iter	start = input.begin();
			return (this->operator()(start, input.end()));
		}
		IJSONValue*	operator()(std::istream& is)
		{
			std::stringstream ss;
			ss << is.rdbuf();
			std::string input = ss.str();
			return (this->operator()(input));
		}
};

#endif

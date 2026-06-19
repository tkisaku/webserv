#include "JSONParser.hpp"

#include <algorithm>
#include <sstream>

namespace
{
void skip_ws(Iter& cur, const Iter& end)
{
	while (cur != end && std::isspace(static_cast<unsigned char>(*cur))) ++cur;
}
bool expect(Iter& cur, const Iter& end, const std::string& target)
{
	if (static_cast<size_t>(end - cur) < target.length()) return (false);
	if (std::equal(target.begin(), target.end(), cur))
	{
		cur += target.length();
		return (true);
	}
	return (false);
}
}  // namespace

IJSONValue* NullParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	if (expect(cur, end, "null")) return (new JSONNull());
	throw std::runtime_error("syntax error: expected 'null'");
}

IJSONValue* BooleanParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	if (expect(cur, end, "true")) return (new JSONBoolean(true));
	if (expect(cur, end, "false")) return (new JSONBoolean(false));
	throw std::runtime_error("syntax error: expected 'true' or 'false'");
}

IJSONValue* StringParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	expect(cur, end, "\"");
	Iter closing_quote = std::find(cur, end, '"');
	if (closing_quote == end) throw std::runtime_error("syntax error: unclosed double quote");
	std::string content(cur, closing_quote);
	cur = closing_quote + 1;
	return (new JSONString(content));
}

IJSONValue* NumberParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	Iter num_end = cur;
	while (num_end != end && (std::isdigit(*num_end) || std::strchr("-eE.", *num_end))) ++num_end;
	std::string s(cur, num_end);
	char*       endp;
	double      value    = std::strtod(s.c_str(), &endp);
	size_t      consumed = endp - s.c_str();
	if (consumed != s.size()) throw std::runtime_error("syntax error: invalid format number");
	cur += consumed;
	return (new JSONNumber(value));
}

IJSONValue* ArrayParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	expect(cur, end, "[");
	if (expect(cur, end, "]")) return (new JSONArray());
	std::vector<IJSONValue*> elements;
	while (cur != end)
	{
		try
		{
			IJSONValue* val = (*valueP)(cur, end);
			elements.push_back(val);
		}
		catch (std::runtime_error& e)
		{
			cleanup(elements);
			throw;
		}
		skip_ws(cur, end);
		if (expect(cur, end, ",")) continue;
		if (expect(cur, end, "]")) break;
		cleanup(elements);
		throw std::runtime_error("syntax error: expected ','");
	}
	return (new JSONArray(elements));
}

void ArrayParser::cleanup(std::vector<IJSONValue*>& v) const
{
	for (std::vector<IJSONValue*>::iterator it = v.begin(); it != v.end(); ++it) delete *it;
	v.clear();
}

IJSONValue* ObjectParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	expect(cur, end, "{");
	if (expect(cur, end, "}")) return (new JSONObject);
	std::map<std::string, IJSONValue*> members;
	while (cur != end)
	{
		JSONString* key = 0;
		try
		{
			key = dynamic_cast<JSONString*>((*stringP)(cur, end));
			if (!expect(cur, end, ":"))
			{
				throw std::runtime_error("syntax error: expected ':'");
			}
			IJSONValue* val      = (*valueP)(cur, end);
			members[key->data()] = val;
			delete (key);
		}
		catch (std::runtime_error& e)
		{
			delete (key);
			cleanup(members);
			throw;
		}
		skip_ws(cur, end);
		if (expect(cur, end, ",")) continue;
		if (expect(cur, end, "}")) break;
		cleanup(members);
		throw std::runtime_error("syntax error: expected ','");
	}
	return (new JSONObject(members));
}

ValueParser::ValueParser(void)
{
	nullP   = new NullParser;
	boolP   = new BooleanParser;
	stringP = new StringParser;
	numP    = new NumberParser;
	arrayP  = new ArrayParser(this);
	objectP = new ObjectParser(dynamic_cast<StringParser*>(stringP), this);
}

IJSONValue* ValueParser::operator()(Iter& cur, const Iter& end) const
{
	skip_ws(cur, end);
	if (*cur == 'n') return ((*nullP)(cur, end));
	if (*cur == 't' || *cur == 'f') return ((*boolP)(cur, end));
	if (*cur == '"') return ((*stringP)(cur, end));
	if (std::isdigit(*cur) || *cur == '-') return ((*numP)(cur, end));
	if (*cur == '[') return (*arrayP)(cur, end);
	if (*cur == '{') return (*objectP)(cur, end);
	throw std::runtime_error("syntax error: unexpected token");
}

IJSONValue* JSONParser::operator()(const std::string& input)
{
	Iter start = input.begin();
	return (this->operator()(start, input.end()));
}

IJSONValue* JSONParser::operator()(std::istream& is)
{
	std::stringstream ss;
	ss << is.rdbuf();
	std::string input = ss.str();
	return (this->operator()(input));
}

#ifndef JSONPARSER_HPP
#define JSONPARSER_HPP

#include <cctype>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "JSONValue.hpp"

typedef std::string::const_iterator Iter;

class IParser
{
public:
	IParser(void) {}
	virtual ~IParser() {}
	virtual IJSONValue* operator()(Iter& cur, const Iter& end) const = 0;

private:
	IParser(const IParser&);
	IParser& operator=(const IParser&) const;
};

class NullParser : public IParser
{
public:
	IJSONValue* operator()(Iter& cur, const Iter& end) const;
};

class BooleanParser : public IParser
{
public:
	IJSONValue* operator()(Iter& cur, const Iter& end) const;
};

class StringParser : public IParser
{
public:
	IJSONValue* operator()(Iter& cur, const Iter& end) const;
};

class NumberParser : public IParser
{
public:
	IJSONValue* operator()(Iter& cur, const Iter& end) const;
};

class ArrayParser : public IParser
{
public:
	inline ArrayParser(const IParser* vp) : value_p_(vp) {}
	IJSONValue* operator()(Iter& cur, const Iter& end) const;

private:
	void           cleanup_(std::vector<IJSONValue*>& v) const;
	const IParser* value_p_;
};

class ObjectParser : public IParser
{
public:
	ObjectParser(const StringParser* sp, const IParser* vp) : string_p_(sp), value_p_(vp) {}
	IJSONValue* operator()(Iter& cur, const Iter& end) const;

private:
	void cleanup_(std::map<std::string, IJSONValue*>& m) const
	{
		for (std::map<std::string, IJSONValue*>::iterator it = m.begin(); it != m.end(); ++it)
		{
			delete it->second;
		}
		m.clear();
	}
	const StringParser* string_p_;
	const IParser*      value_p_;
};

class ValueParser : public IParser
{
public:
	ValueParser(void);
	~ValueParser()
	{
		delete null_p_;
		delete bool_p_;
		delete string_p_;
		delete num_p_;
		delete array_p_;
		delete object_p_;
	}
	IJSONValue* operator()(Iter& cur, const Iter& end) const;

private:
	IParser* null_p_;
	IParser* bool_p_;
	IParser* string_p_;
	IParser* num_p_;
	IParser* array_p_;
	IParser* object_p_;
};

class JSONParser : public ValueParser
{
public:
	using ValueParser::operator();
	IJSONValue*        operator()(const std::string& input);
	IJSONValue*        operator()(std::istream& is);
};

#endif

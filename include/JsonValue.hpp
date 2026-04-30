#ifndef JSONVALUE_HPP_
#define JSONVALUE_HPP_

#include <cstddef>
#include <iostream>

class IJsonValue
{
	public:
	virtual ~IJsonValue(){};
	virtual void print(std::ostream& os) const = 0;

	protected:
	IJsonValue(void) {}

	private:
	IJsonValue(const IJsonValue&);
	IJsonValue& operator=(const IJsonValue&);
};

std::ostream& operator<<(std::ostream& os, IJsonValue* json_value)
{
	json_value->print(os);
	return (os);
}

template <typename T>
class JsonValue : public IJsonValue
{
	public:
	~JsonValue() { delete data_; }
	const T* data(void) const { return (data_); }

	protected:
	JsonValue(void) : data_(NULL) {}
	JsonValue(T* data) : data_(data) {}

	private:
	T* data_;
};

class JsonNull : public JsonValue<void*>
{
	public:
	JsonNull(void) : JsonValue<void*>() {}
	~JsonNull() {}
	void print(std::ostream& os) const { os << "null"; }
};

class JsonBoolean : public JsonValue<bool>
{
	public:
	JsonBoolean(void) : JsonValue(new bool()) {}
	JsonBoolean(bool value) : JsonValue(new bool(value)) {}
	~JsonBoolean() {}
	void print(std::ostream& os) const { os << (*data() ? "true" : "false"); }
};

class JsonNumber : public JsonValue<double>
{
	public:
	JsonNumber(void) : JsonValue(new double()) {}
	JsonNumber(double number) : JsonValue(new double(number)) {}
	~JsonNumber() {}
	void print(std::ostream& os) const { os << *data(); }
};

#include <string>
class JsonString : public JsonValue<std::string>
{
	public:
	JsonString(void) : JsonValue(new std::string()) {}
	JsonString(const std::string& string) : JsonValue(new std::string(string))
	{
	}
	~JsonString() {}
	void print(std::ostream& os) const { os << '"' << *data() << '"'; }
	bool operator<(const JsonString& rhs) const
	{
		return (data() < rhs.data());
	}
};

#include <vector>
class JsonArray : public JsonValue<std::vector<IJsonValue*> >
{
	public:
	JsonArray(void) : JsonValue(new std::vector<IJsonValue*>()) {}
	JsonArray(const std::vector<IJsonValue*>& array)
		: JsonValue(new std::vector<IJsonValue*>(array))
	{
	}
	~JsonArray()
	{
		for (std::vector<IJsonValue*>::const_iterator it = data()->begin();
			 it != data()->end(); ++it)
			delete *it;
	}
	void print(std::ostream& os) const
	{
		os << "[";
		for (std::vector<IJsonValue*>::const_iterator it = data()->begin();
			 it != data()->end(); ++it)
		{
			if (it != data()->begin()) os << ", ";
			(*it)->print(os);
		}
		os << "]";
	}
};

#include <map>
class JsonObject : public JsonValue<std::map<JsonString*, IJsonValue*> >
{
	public:
	JsonObject(void) : JsonValue(new std::map<JsonString*, IJsonValue*>) {}
	JsonObject(const std::map<JsonString*, IJsonValue*> object)
		: JsonValue(new std::map<JsonString*, IJsonValue*>(object))
	{
	}
	~JsonObject()
	{
		for (std::map<JsonString*, IJsonValue*>::const_iterator it =
				 data()->begin();
			 it != data()->end(); ++it)
		{
			delete it->first;
			delete it->second;
		}
	}
	void print(std::ostream& os) const
	{
		os << "{";
		for (std::map<JsonString*, IJsonValue*>::const_iterator it =
				 data()->begin();
			 it != data()->end(); ++it)
		{
			if (it != data()->begin()) os << ", ";
			it->first->print(os);
			os << ":";
			it->second->print(os);
		}
		os << "}";
	}
};

#endif

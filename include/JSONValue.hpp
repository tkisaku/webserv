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

std::ostream& operator<<(std::ostream& os, IJsonValue& json_value)
{
	json_value-.print(os);
	return (os);
}

template <typename T>
class JsonValue : public IJsonValue
{
	public:
	~JsonValue() {}
	const T& data(void) const { return (data_); }
	protected:
		JsonValue(T* data) : data_(data) {}
	private:
		typename T data_;
};

class JsonNull : public JsonValue<void*>
{
	public:
		JsonNull(void) : JsonValue<void*>(0) {}
		~JsonNull() {}
		void print(std::ostream& os) const { os << "null"; }
};

class JsonBoolean : public JsonValue<bool>
{
	public:
		JsonBoolean(bool value) : JsonValue(value) {}
		~JsonBoolean() {}
		void print(std::ostream& os) const { os << (data() ? "true" : "false"); }
};

class JsonNumber : public JsonValue<double>
{
	public:
		JsonNumber(double number) : JsonValue(number) {}
		~JsonNumber() {}
		void print(std::ostream& os) const { os << data(); }
};

#include <string>
class JsonString : public JsonValue<std::string>
{
	public:
		JsonString(const std::string& string) : JsonValue(string) {}
		~JsonString() {}
		void print(std::ostream& os) const { os << '"' << data() << '"'; }
		bool operator<(const JsonString& rhs) const { return (data() < rhs.data()); }
};

#include <vector>
class JsonArray : public JsonValue<std::vector<IJsonValue*> >
{
	public:
	JsonArray(const std::vector<IJsonValue*>& array): JsonValue(array) {}
	~JsonArray()
	{
		for (std::vector<IJsonValue*>::const_iterator it = data().begin(); it != data().end(); ++it)
			delete *it;
	}
	void print(std::ostream& os) const
	{
		os << "[";
		for (std::vector<IJsonValue*>::const_iterator it = data().begin();
			 it != data().end(); ++it)
		{
			if (it != data().begin())
				os << ", ";
			it->print(os);
		}
		os << "]";
	}
};

#include <map>
class JsonObject : public JsonValue<std::map<JsonString*, IJsonValue*> >
{
	public:
	JsonObject(const std::map<JsonString*, IJsonValue*> object): JsonValue(object) {}
	~JsonObject()
	{
		for (std::map<JsonString*, IJsonValue*>::const_iterator it = data()->begin(); it != data()->end(); ++it)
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
			if (it != data()->begin())
				os << ", ";
			it->first->print(os);
			os << ":";
			it->second->print(os);
		}
		os << "}";
	}
};

#endif

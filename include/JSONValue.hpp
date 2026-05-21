#ifndef JSONVALUE_HPP_
#define JSONVALUE_HPP_

#include <cstddef>
#include <iostream>

class IJSONValue
{
	public:
		virtual ~IJSONValue(){};
		virtual void print(std::ostream& os) const = 0;
	protected:
		IJSONValue(void) {}
	private:
		IJSONValue(const IJSONValue&);
		IJSONValue& operator=(const IJSONValue&);
};

inline std::ostream& operator<<(std::ostream& os, const IJSONValue& json_value)
{
	json_value.print(os);
	return (os);
}

template <typename T>
class JSONValue : public IJSONValue
{
	public:
	~JSONValue() {}
	const T& data(void) const { return (data_); }
	protected:
		JSONValue(T data) : data_(data) {}
	private:
		T data_;
};

class JSONNull : public JSONValue<void*>
{
	public:
		JSONNull(void) : JSONValue<void*>(0) {}
		~JSONNull() {}
		void print(std::ostream& os) const { os << "null"; }
};

class JSONBoolean : public JSONValue<bool>
{
	public:
		JSONBoolean(bool value) : JSONValue(value) {}
		~JSONBoolean() {}
		void print(std::ostream& os) const { os << (data() ? "true" : "false"); }
};

class JSONNumber : public JSONValue<double>
{
	public:
		JSONNumber(double number) : JSONValue(number) {}
		~JSONNumber() {}
		void print(std::ostream& os) const { os << data(); }
};

#include <string>
class JSONString : public JSONValue<std::string>
{
	public:
		JSONString(const std::string& string) : JSONValue(string) {}
		~JSONString() {}
		void print(std::ostream& os) const { os << '"' << data() << '"'; }
		bool operator<(const JSONString& rhs) const { return (data() < rhs.data()); }
};

#include <vector>
class JSONArray : public JSONValue<std::vector<IJSONValue*>* >
{
	public:
		JSONArray(void): JSONValue(new std::vector<IJSONValue*>) {}
		JSONArray(std::vector<IJSONValue*>* array): JSONValue(array) {}
		~JSONArray()
		{
			for (std::vector<IJSONValue*>::const_iterator it = data()->begin(); it != data()->end(); ++it)
				delete *it;
			delete (data());
		}
		void print(std::ostream& os) const
		{
			os << "[";
			for (std::vector<IJSONValue*>::const_iterator it = data()->begin();
				 it != data()->end(); ++it)
			{
				if (it != data()->begin())
					os << ", ";
				(*it)->print(os);
			}
			os << "]";
		}
	private:
		JSONArray(const JSONArray&);
		JSONArray&	operator=(const JSONArray&);
};

#include <map>
class JSONObject : public JSONValue<std::map<std::string, IJSONValue*>* >
{
	public:
		JSONObject(void): JSONValue(new std::map<std::string, IJSONValue*>) {}
		JSONObject(std::map<std::string, IJSONValue*> *object): JSONValue(object) {}
		~JSONObject()
		{
			for (std::map<std::string, IJSONValue*>::const_iterator it = data()->begin(); it != data()->end(); ++it)
			{
				delete it->second;
			}
			delete (data());
		}
		void print(std::ostream& os) const
		{
			os << "{";
			for (std::map<std::string, IJSONValue*>::const_iterator it = data()->begin(); it != data()->end(); ++it)
			{
				if (it != data()->begin())
					os << ", ";
				os << "\"" << it->first << "\"";
				os << ":";
				it->second->print(os);
			}
			os << "}";
		}
	private:
		JSONObject(const JSONObject&);
		JSONObject&	operator=(const JSONObject&);
};

#endif

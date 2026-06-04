#ifndef JSONVALUE_HPP_
#define JSONVALUE_HPP_

#include <cstddef>
#include <iostream>

class IJSONValue
{
	public:
		IJSONValue(void) {}
		virtual ~IJSONValue() {}
		virtual void	print(std::ostream& os) const = 0;
	private:
		IJSONValue(const IJSONValue&);
		IJSONValue&	operator=(const IJSONValue&);
};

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
		JSONNull(void);
		~JSONNull();
		void print(std::ostream& os) const;
};

class JSONBoolean : public JSONValue<bool>
{
	public:
		JSONBoolean(bool value);
		~JSONBoolean();
		void print(std::ostream& os) const;
};

class JSONNumber : public JSONValue<double>
{
	public:
		JSONNumber(double number);
		~JSONNumber();
		void print(std::ostream& os) const;
};

#include <string>
class JSONString : public JSONValue<std::string>
{
	public:
		JSONString(const std::string& string);
		~JSONString();
		void print(std::ostream& os) const;
		bool operator<(const JSONString& rhs) const;
};

#include <vector>
class JSONArray : public JSONValue<std::vector<IJSONValue*> >
{
	public:
		JSONArray(void);
		JSONArray(const std::vector<IJSONValue*>& array);
		~JSONArray();
		void print(std::ostream& os) const;
	private:
		JSONArray(const JSONArray&);
		JSONArray&	operator=(const JSONArray&);
};

#include <map>
class JSONObject : public JSONValue<std::map<std::string, IJSONValue*> >
{
	public:
		JSONObject(void);
		JSONObject(const std::map<std::string, IJSONValue*> &object);
		~JSONObject();
		void print(std::ostream& os) const;
	private:
		JSONObject(const JSONObject&);
		JSONObject&	operator=(const JSONObject&);
};

#endif

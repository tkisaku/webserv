#include "Config.hpp"

Config::Config(const JsonObject& obj)
{
	std::map<JsonString*, IJsonValue*>::const_iterator it =
		obj.data()->find("servers");
	if (it == obj.data()->end())
		throw std::runtime_error("\"servers\" not found");
	JsonArray* server_array = dynamic_cast<JsonArray*>(it->second);
	if (!server_array)
		throw std::runtime_error("incvalid value in \"serveers\"");
	for (std::vector<IJsonValue*>::const_iterator it =
			 server_array->data()->begin();
		 it != server_array->data().end(); ++it)
	{
		if (!(JsonObject* serv_obj = dynamic_cast<JsonObject*>(*it)))
			throw("invalid value in array of \"servers\"");
		try
		{
			servers_.push_back(Server(*serv_obj));
		}
		catch
		{
			throw;
		}
	}
}

Server::Server(const JsonObject& obj)
{
	try
	{
		setListens(obj);
		setClientMaxBodySize(obj);
		setErrorPages(obj);
		setLocations(obj);
		return;
	}
	catch
	{
		throw;
	}
}

void Server::setListens(const JsonObject& obj)
{
	std::map<JsonString*, IJsonValue*>::const_iterator it =
		obj.data()->find("listens");
	if (it == obj.data()->end())
		throw std::runtime_error("\"listens\" not found");
	JsonArray* listen_array = dynamic_cast<JsonArray*>(it->second);
	if (!listen_array)
		throw std::runtime_error("incvalid value in \"listens\"");
	for (std::vector<IJsonValue*>::const_iterator it =
			 listen_array->data()->begin();
		 it != listen_array->data().end(); ++it)
	{
		if (!(JsonNumber* listen_number = dynamic_cast<JsonNumber*>(*it)))
			throw("invalid value in array of \"listens\"");
		try
		{
			listens_.push_back(Server(*listen_number));
		}
		catch
		{
			throw;
		}
	}
}

void Server::setClientMaxBodySize(const JsonObject& obj)
{
	std::map<JsonString*, IJsonValue*>::const_iterator it =
		obj.data()->find("client_max_body_size");
	if (it == obj.data()->end())
		throw std::runtime_error("\"client_max_body_size\" not found");
	JsonNumber* max_size_number = dynamic_cast<JsonNumber*>(it->second);
	if (!max_size_number)
		throw std::runtime_error("invalid value in \"client_max_body_size\"");
	double tmp_data = max_size_number->data();
	// validation of value
	client_max_body_size_ = tmp_data;
}

void Server::setErrorPages(const JsonObject& obj) {}

void Server::setLocations(const JsonObject& obj) {}

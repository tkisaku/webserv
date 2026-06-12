#include "Config.hpp"
#include "utils.hpp"

LocationConf::LocationConf(const JSONObject& obj)
{
	set_path_(obj);
	set_methods_(obj);
	set_root_(obj);
	set_index_(obj);
	set_client_max_body_size_(obj);
	set_upload_store_(obj);
	set_cgi_(obj);
	set_redirect_(obj);
	if (root_.empty() && !redirect_.is_set())
		throw std::invalid_argument(
			"Either \"root\" or \"redirect\" must be configured");
	if (root_.empty() && !redirect_.is_set())
		throw std::invalid_argument("\"root\" and \"redirect\" cannot coexist");
}

std::ostream& operator<<(std::ostream& os, const LocationConf& location_conf)
{
	os << "{";
	os << "path:" << location_conf.path() << ", ";
	os << "methods:";
	for (std::set<std::string>::const_iterator it =
			 location_conf.methods().begin();
		 it != location_conf.methods().end(); ++it)
		os << *it << ", ";
	os << "root:"
	   << (location_conf.root().empty() ? "null" : location_conf.root())
	   << ", ";
	os << "index:"
	   << (location_conf.index().empty() ? "null" : location_conf.index())
	   << ", ";
	os << "client max body size:" << location_conf.client_max_body_size() << ", ";
	os << "upload store:"
	   << (location_conf.upload_store().empty() ? "null"
												: location_conf.upload_store())
	   << ", ";
	for (std::map<std::string, std::string>::const_iterator it =
			 location_conf.cgi_table().begin();
		 it != location_conf.cgi_table().end(); ++it)
		os << it->first << ":" << it->second << ", ";
	os << "redirect:";
	if (location_conf.redirect().is_set())
		os << location_conf.redirect();
	else
		os << "null";
	os << " }";
	return (os);
}

void LocationConf::set_path_(const JSONObject& obj)
{
	JSONString* path_string =
		dynamic_cast<JSONString*>(expect_key(obj, "path"));
	if (!path_string)
		throw std::invalid_argument("invalid value in array of \"path\"");
	try
	{
		path_ = normalize_path(path_string->data());
	}
	catch (const std::invalid_argument& e)
	{
		throw std::invalid_argument("invalid value in array of \"path\"");
	}
}

void LocationConf::set_methods_(const JSONObject& obj)
{
	JSONArray* methods_array =
		dynamic_cast<JSONArray*>(expect_key(obj, "methods"));
	if (!methods_array)
		throw std::invalid_argument("invalid value in array of \"methods\"");
	for (std::vector<IJSONValue*>::const_iterator it =
			 methods_array->data().begin();
		 it != methods_array->data().end(); ++it)
	{
		JSONString* method = dynamic_cast<JSONString*>(*it);
		if (!method)
			throw std::invalid_argument(
				"invalid value in array of \"methods\"");
		if (method->data() != "GET" && method->data() != "POST" &&
			method->data() != "DELETE")
			throw std::invalid_argument("invalid HTTP method" + method->data());
		methods_.insert(method->data());
	}
}

void LocationConf::set_root_(const JSONObject& obj)
{
	IJSONValue* value = find_key(obj, "root");
	JSONNull* null_root = dynamic_cast<JSONNull*>(value);
	if (null_root) return;
	JSONString* root_string = dynamic_cast<JSONString*>(value);
	if (!root_string)
		throw std::invalid_argument("invalid value in array of \"root\"");
	try
	{
		root_ = normalize_path(root_string->data());
	}
	catch (const std::invalid_argument& e)
	{
		throw std::invalid_argument("invalid value in array of \"root\"");
	}
}

void LocationConf::set_index_(const JSONObject& obj)
{
	IJSONValue* value = find_key(obj, "index");
	JSONNull* null_index = dynamic_cast<JSONNull*>(value);
	if (null_index) return;
	JSONString* index_string = dynamic_cast<JSONString*>(value);
	if (!index_string)
		throw std::invalid_argument("invalid value in array of \"index\"");
	try
	{
		index_ = normalize_path(index_string->data());
	}
	catch (const std::invalid_argument& e)
	{
		throw std::invalid_argument("invalid value in array of \"index\"");
	}
}

void LocationConf::set_client_max_body_size_(const JSONObject& obj)
{
	JSONNumber* max_size_number =
		dynamic_cast<JSONNumber*>(expect_key(obj, "client_max_body_size"));
	if (!max_size_number)
		throw std::invalid_argument(
			"invalid value in \"client_max_body_size\"");
	double tmp_data = max_size_number->data();
	if (tmp_data < 0 || !is_integer(tmp_data) ||
		tmp_data > MAX_CLIENT_MAX_BODY_SIZE)
		throw std::invalid_argument(
			"invalid value in \"client_max_body_size\"");
	client_max_body_size_ = static_cast<std::size_t>(tmp_data);
}

void LocationConf::set_upload_store_(const JSONObject& obj)
{
	IJSONValue* value = find_key(obj, "upload_store");
	JSONNull* null_upload_store = dynamic_cast<JSONNull*>(value);
	if (null_upload_store) return;
	JSONString* upload_store_string = dynamic_cast<JSONString*>(value);
	if (!upload_store_string)
		throw std::invalid_argument(
			"invalid value in array of \"upload_store\"");
	try
	{
		upload_store_ = normalize_path(upload_store_string->data());
	}
	catch (const std::invalid_argument& e)
	{
		throw std::invalid_argument("invalid value in array of \"upload_store\"");
	}
}

void LocationConf::set_cgi_(const JSONObject& obj)
{
	IJSONValue* value = find_key(obj, "cgi");
	JSONNull* null_cgi = dynamic_cast<JSONNull*>(value);
	if (null_cgi) return;
	JSONObject* cgi_obj = dynamic_cast<JSONObject*>(value);
	if (!cgi_obj)
		throw std::invalid_argument("invalid value in array of \"cgi\"");
	for (std::map<std::string, IJSONValue*>::const_iterator it =
			 cgi_obj->data().begin();
		 it != cgi_obj->data().end(); ++it)
	{
		std::string extention = it->first;
		if (extention.empty() || extention[0] != '.' || extention[extention.size() - 1] == '.')
			throw std::invalid_argument("invalid value for cgi");
		JSONString* exe_path = dynamic_cast<JSONString*>(it->second);
		if (!exe_path || exe_path->data().empty())
			throw std::invalid_argument("invalid value for cgi");
		try
		{
			std::string	normalized = normalize_path(exe_path->data());
			if (!is_absolute_path(normalized))
				throw std::invalid_argument("invalid value in array of \"cgi\"");
			cgi_table_.insert(std::make_pair(extention, normalized));
		}
		catch (const std::invalid_argument& e)
		{
			throw std::invalid_argument("invalid value in array of \"cgi\"");
		}
	}
}

void LocationConf::set_redirect_(const JSONObject& obj)
{
	IJSONValue* value = find_key(obj, "redirect");
	JSONNull* null_rediretc = dynamic_cast<JSONNull*>(value);
	if (null_rediretc) return;
	JSONObject* redirect_obj = dynamic_cast<JSONObject*>(value);
	if (!redirect_obj)
		throw std::invalid_argument("invalid value in array of \"redirect\"");
	redirect_ = RedirectConf(*redirect_obj);
}

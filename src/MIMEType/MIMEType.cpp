#include "MIMEType.hpp"

#include <cctype>

struct MIMEEntry
{
	const char* extension;
	const char* type_name;
};

static const MIMEEntry mime_table[] = {
	{"html", "text/html"},		  {"htm", "text/html"},
	{"css", "text/css"},		  {"js", "application/javascript"},
	{"json", "application/json"}, {"xml", "text/xml"},
	{"txt", "text/plain"},		  {"csv", "text/csv"},
	{"png", "image/png"},		  {"jpg", "image/jpeg"},
	{"jpeg", "image/jpeg"},		  {"gif", "image/gif"},
	{"svg", "image/svg+xml"},	  {"ico", "image/x-icon"},
	{"webp", "image/webp"},		  {"woff", "font/woff"},
	{"woff2", "font/woff2"},	  {"ttf", "font/ttf"},
	{"pdf", "application/pdf"},	  {"zip", "application/zip"},
	{"gz", "application/gzip"},	  {"mp4", "video/mp4"},
	{"mp3", "audio/mpeg"},		  {NULL, NULL}};

std::string mime_detect_content_type(const std::string& file_path)
{
	std::size_t dot_pos = file_path.rfind('.');
	if (dot_pos == std::string::npos || dot_pos == file_path.length() - 1)
		return "application/octet-stream";

	std::size_t slash_pos = file_path.rfind('/');
	if (slash_pos != std::string::npos && dot_pos < slash_pos)
		return "application/octet-stream";

	std::string ext = file_path.substr(dot_pos + 1);
	for (std::size_t i = 0; i < ext.size(); ++i)
		ext[i] =
			static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));

	for (const MIMEEntry* it = mime_table; it->extension != NULL; ++it)
	{
		if (ext == it->extension) return it->type_name;
	}
	return "application/octet-stream";
}

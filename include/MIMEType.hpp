#ifndef MIME_TYPES_HPP
#define MIME_TYPES_HPP

#include <string>

std::string mime_detect_content_type(const std::string& file_path);
bool mime_is_text_type(const std::string& content_type);
std::string mime_with_charset(const std::string& content_type,
							  const std::string& charset = "utf-8");

#endif

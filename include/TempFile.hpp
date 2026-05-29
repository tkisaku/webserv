#ifndef TEMPFILE_HPP
#define TEMPFILE_HPP

#include <streambuf>
#include <string>

class TempFile
{
	public:
	~TempFile();
	TempFile();

	void append(const std::string &str);
	void append(const char* s, std::streamsize n);
	void copy_from(const std::string& src_filename);
	const std::string& file_path() const;

	private:
	std::string file_path_;
};
#endif

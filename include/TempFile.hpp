#include <streambuf>
#include <string>

class TempFile
{
	public:
	~TempFile();
	TempFile();

	void append(const char* s, std::streamsize n);
	void copy_from(const std::string& src_filename);
	const std::string& file_path() const;

	private:
	std::string file_path_;
};

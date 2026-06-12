#include <fstream>
#include <stdexcept>
#include <string>

void copy_stream(std::ofstream &dst, std::ifstream &src, const std::string &ctx)
{
	if (!src) throw std::runtime_error(ctx + ": Failed to open source file");
	if (!dst)
		throw std::runtime_error(ctx + ": Failed to open destination file");
	dst << src.rdbuf();
	if (!src.eof() && (src.fail() || !dst))
		throw std::runtime_error(ctx + ": Failed to copy");
}

void copy_file_with_overwrite(const std::string &dst_file_path,
							  const std::string &src_file_path)
{
	std::ofstream dst(dst_file_path.c_str(),
					  std::ios::trunc | std::ios::binary);
	std::ifstream src(src_file_path.c_str(), std::ios::in | std::ios::binary);
	copy_stream(dst, src, "copy_file_with_overwrite");
}

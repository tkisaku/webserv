#include <fstream>
#include <stdexcept>
#include <string>
void copy_file_with_overwrite(const std::string& dst_file_path,
							  const std::string& src_file_path)
{
	std::ifstream src(src_file_path.c_str(), std::ios::in | std::ios::binary);
	if (!src)
		throw std::runtime_error(
			"copy_file_with_overwrite: Failed to open source file");

	std::ofstream dst(dst_file_path.c_str(),
					  std::ios::trunc | std::ios::binary);
	if (!dst)
		throw std::runtime_error(
			"copy_file_with_overwrite: Failed to open destination file");

	dst << src.rdbuf();
	if (src.fail() || !dst)
		throw std::runtime_error("copy_file_with_overwrite: Failed to copy");
}

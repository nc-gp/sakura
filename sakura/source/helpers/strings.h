#pragma once

namespace Sakura
{
	namespace Strings
	{
		std::string getfilename(const std::string& path);
		void getfilename(const char* path, char* out, size_t outSize);
		std::string strip(const std::string& path);
	};
};
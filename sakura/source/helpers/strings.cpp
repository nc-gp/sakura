#include "../client.h"

std::string Sakura::Strings::getfilename(const std::string& path)
{
	const size_t slash = path.find_last_of("/\\");
	const size_t start = (slash == std::string::npos) ? 0 : slash + 1;
	const size_t dot = path.find_last_of('.');
	if (dot == std::string::npos || dot < start)
		return path.substr(start);
	return path.substr(start, dot - start);
}

void Sakura::Strings::getfilename(const char* path, char* out, const size_t outSize)
{
	if (!out || outSize == 0)
		return;

	if (!path)
	{
		out[0] = '\0';
		return;
	}

	const char* base = path;
	for (const char* p = path; *p; ++p)
	{
		if (*p == '/' || *p == '\\')
			base = p + 1;
	}

	const char* end = base;
	while (*end && *end != '.')
		++end;

	size_t len = static_cast<size_t>(end - base);
	if (len >= outSize)
		len = outSize - 1;

	memcpy(out, base, len);
	out[len] = '\0';
}

std::string Sakura::Strings::strip(const std::string& path)
{
	std::string result = path;
	size_t dot = result.find("models/");
	result.erase(result.begin(), result.begin() + dot + 1);
	return result;
}
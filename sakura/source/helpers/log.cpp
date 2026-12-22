#include "../client.h"
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <string>

void Sakura::Log::File(const char* text, ...)
{
	char buf[1024];
	va_list va_alist;
	va_start(va_alist, text);
	vsnprintf(buf, sizeof(buf), text, va_alist);
	va_end(va_alist);

	char prefix[64] = "";
	struct tm* current_tm = nullptr;
	time_t current_time = time(nullptr);
	if (current_time != (time_t)-1)
		current_tm = localtime(&current_time);

	if (current_tm)
		snprintf(prefix, sizeof(prefix), "[%02d-%02d-%02d %02d:%02d:%02d] ",
			current_tm->tm_mday, current_tm->tm_mon + 1, current_tm->tm_year + 1900,
			current_tm->tm_hour, current_tm->tm_min, current_tm->tm_sec);

	const std::string logPath = std::string(Sakura::CheatDir) + "sakura.log";

	if (FILE* file = fopen(logPath.c_str(), "a+"))
	{
		fputs(prefix, file);
		fputs(buf, file);
		fputs("\n", file);
		fclose(file);
	}
}

void Sakura::Log::Console(const char* text, ...)
{
	char buf[512];
	va_list va_alist;
	va_start(va_alist, text);
	vsnprintf(buf, sizeof(buf), text, va_alist);
	va_end(va_alist);

	g_Engine.Con_DPrintf("%s\n", buf);
}

void Sakura::Lua::Error(const char* errorMsg, ...)
{
	char buf[512];
	va_list va_alist;
	va_start(va_alist, errorMsg);
	vsnprintf(buf, sizeof(buf), errorMsg, va_alist);
	va_end(va_alist);

	Sakura::Log::File("%s", buf);

	float isInDeveloperMode = g_Engine.pfnGetCvarFloat("developer");

	if (isInDeveloperMode)
		Sakura::Log::Console("%s", buf);
}

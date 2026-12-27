#include "config_ini.h"
#include <windows.h>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace Sakura
{
	namespace Config
	{
		namespace Ini
		{
			namespace
			{
				// Keys belonging to removed features. They are ignored (and logged) when found in old configs.
				const char* const kRemovedCvars[] = {
					"kz_bgs",
					"kz_bhop_double",
					"kz_bhop_triple",
					"aa_yaw_sideway",
					"aa_yaw_sideway_key",
					"visual_remove_scope_width",
					"visual_remove_scope_margin",
					"visual_remove_scope_color[0]",
					"visual_remove_scope_color[1]",
					"visual_remove_scope_color[2]",
					"visual_remove_scope_color[3]",
					"snapshot_memory",
					"snapshot_time",
					"visual_deathmark_trans",
					"misc_namestealer",
					"misc_namestealer_time",
					"misc_namestealer_playerlist",
					"misc_namestealer_specs",
					"misc_chatspammer",
					"misc_chatspammer_time",
					"radio_kill_sound",
					"radio_kill_volume",
				};
			}

			std::string TrimAscii(const std::string& value)
			{
				size_t begin = 0;
				while (begin < value.size() && (value[begin] == ' ' || value[begin] == '\t' || value[begin] == '\r' || value[begin] == '\n'))
					++begin;

				size_t end = value.size();
				while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t' || value[end - 1] == '\r' || value[end - 1] == '\n'))
					--end;

				return value.substr(begin, end - begin);
			}

			std::string ToLowerAscii(std::string value)
			{
				for (char& c : value)
					c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
				return value;
			}

			bool ParseFloatValue(const std::string& text, float& out)
			{
				if (text.empty())
					return false;

				char* end = nullptr;
				const float value = std::strtof(text.c_str(), &end);
				if (end == text.c_str())
					return false;

				while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')
					++end;

				if (*end != '\0' || !std::isfinite(value))
					return false;

				out = value;
				return true;
			}

			std::unordered_map<std::string, std::string> ReadCvarValues(const std::string& path)
			{
				std::unordered_map<std::string, std::string> values;

				DWORD bufferSize = 65536;
				std::vector<char> buffer;
				DWORD copied = 0;

				for (int attempt = 0; attempt < 6; ++attempt)
				{
					buffer.assign(bufferSize, '\0');
					copied = GetPrivateProfileSectionA(kCvarSection, buffer.data(), bufferSize, path.c_str());
					if (copied < bufferSize - 2)
						break;
					bufferSize *= 2;
				}

				const char* entry = buffer.data();
				const char* bufferEnd = buffer.data() + copied;

				while (entry < bufferEnd && *entry)
				{
					const size_t length = strlen(entry);
					const char* equals = strchr(entry, '=');

					if (equals)
					{
						const std::string key = ToLowerAscii(TrimAscii(std::string(entry, static_cast<size_t>(equals - entry))));
						const std::string value = TrimAscii(std::string(equals + 1, static_cast<size_t>((entry + length) - (equals + 1))));

						if (!key.empty())
							values[key] = value;
					}

					entry += length + 1;
				}

				return values;
			}

			bool ResolveCvarValue(const std::unordered_map<std::string, std::string>& fileValues,
				const std::string& currentName, std::string& rawValue, const CvarRename*& renamedBy)
			{
				renamedBy = nullptr;
				const std::string normalized = ToLowerAscii(currentName);

				auto it = fileValues.find(normalized);
				if (it != fileValues.end())
				{
					rawValue = it->second;
					return true;
				}

				for (const CvarRename& rename : kCvarRenames)
				{
					if (normalized != ToLowerAscii(rename.newName))
						continue;

					auto oldIt = fileValues.find(ToLowerAscii(rename.oldName));
					if (oldIt != fileValues.end())
					{
						rawValue = oldIt->second;
						renamedBy = &rename;
						return true;
					}
				}

				return false;
			}

			bool IsRemovedCvar(const std::string& key)
			{
				for (const char* removed : kRemovedCvars)
				{
					if (key == removed)
						return true;
				}

				// Older builds stored flashcheck per weapon as legit[N].flash_check[_percentage].
				if (key.rfind("legit[", 0) == 0 && key.find("].flash_check") != std::string::npos)
					return true;

				return false;
			}

			void MigrateLegacyMenuColors(int fileVersion, float comboBgColor[4], float sliderBgColor[4])
			{
				if (fileVersion >= kConfigVersion)
					return;

				// Migrate the legacy placeholder colours that were never applied to the menu.
				if (fabsf(comboBgColor[0] - 0.4705f) < 0.002f &&
					fabsf(comboBgColor[1] - 0.4705f) < 0.002f &&
					fabsf(comboBgColor[2] - 0.4705f) < 0.002f)
				{
					comboBgColor[0] = 0.125f;
					comboBgColor[1] = 0.098f;
					comboBgColor[2] = 0.149f;
					comboBgColor[3] = 1.0f;
				}

				if (fabsf(sliderBgColor[0] - 0.0745f) < 0.002f &&
					fabsf(sliderBgColor[1] - 0.0862f) < 0.002f &&
					fabsf(sliderBgColor[2] - 0.1019f) < 0.002f)
				{
					sliderBgColor[0] = 0.290f;
					sliderBgColor[1] = 0.239f;
					sliderBgColor[2] = 0.322f;
					sliderBgColor[3] = 1.0f;
				}
			}

			void MigrateLegacyNotificationColors(int fileVersion, float bgColor[4], float timeColor[4], float textColor[4])
			{
				if (fileVersion >= kConfigVersion)
					return;

				// v1 used flat gray/white notification defaults; move untouched colors to the theme palette.
				if (fabsf(bgColor[0] - 0.2f) < 0.002f &&
					fabsf(bgColor[1] - 0.2f) < 0.002f &&
					fabsf(bgColor[2] - 0.2f) < 0.002f)
				{
					bgColor[0] = 0.11f;
					bgColor[1] = 0.08f;
					bgColor[2] = 0.14f;
				}

				if (fabsf(timeColor[0] - 1.0f) < 0.002f &&
					fabsf(timeColor[1] - 1.0f) < 0.002f &&
					fabsf(timeColor[2] - 1.0f) < 0.002f)
				{
					timeColor[0] = 0.97f;
					timeColor[1] = 0.50f;
					timeColor[2] = 0.70f;
				}

				if (fabsf(textColor[0] - 1.0f) < 0.002f &&
					fabsf(textColor[1] - 1.0f) < 0.002f &&
					fabsf(textColor[2] - 1.0f) < 0.002f)
				{
					textColor[0] = 0.95f;
					textColor[1] = 0.94f;
					textColor[2] = 0.95f;
				}
			}
		}
	}
}

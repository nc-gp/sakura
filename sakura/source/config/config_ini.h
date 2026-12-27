#ifndef _CONFIG_INI_H_
#define _CONFIG_INI_H_

#include <string>
#include <unordered_map>

namespace Sakura
{
	namespace Config
	{
		namespace Ini
		{
			inline constexpr int kConfigVersion = 2;
			inline constexpr const char* kConfigSection = "SAKURA";
			inline constexpr const char* kCvarSection = "CVAR";
			inline constexpr const char* kVersionKey = "Version";
			inline constexpr const char* kConfigExtension = ".ini";

			struct CvarRename
			{
				const char* oldName;
				const char* newName;
			};

			// Historical keys renamed in older Sakura builds. Old values are loaded into the new key.
			inline constexpr CvarRename kCvarRenames[] = {
				{ "legit_autoscope", "legit_fastzoom" },
				{ "rage_missed_shot_alert", "notifications_missed_shot_spread" },
			};

			std::string TrimAscii(const std::string& value);
			std::string ToLowerAscii(std::string value);
			bool ParseFloatValue(const std::string& text, float& out);
			std::unordered_map<std::string, std::string> ReadCvarValues(const std::string& path);
			bool ResolveCvarValue(const std::unordered_map<std::string, std::string>& fileValues,
				const std::string& currentName, std::string& rawValue, const CvarRename*& renamedBy);
			bool IsRemovedCvar(const std::string& key);
			void MigrateLegacyMenuColors(int fileVersion, float comboBgColor[4], float sliderBgColor[4]);
			void MigrateLegacyNotificationColors(int fileVersion, float bgColor[4], float timeColor[4], float textColor[4]);
		}
	}
}

#endif

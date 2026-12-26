#include "../client.h"
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

CVARlist cvar;
StringFinder names; 
std::vector<Entry> entries;

int Sakura::Config::SelectedConfig = 0;
int Sakura::Config::DefaultConfig = 0;
int Sakura::Config::ConfigCount = 0;
std::vector<std::string> Sakura::Config::List;

const std::string configExtension = /*.ini*/".ini";

namespace
{
	constexpr int kConfigVersion = 1;
	constexpr const char* kConfigSection = "SAKURA";
	constexpr const char* kCvarSection = "CVAR";
	constexpr const char* kVersionKey = "Version";

	struct CvarRename
	{
		const char* oldName;
		const char* newName;
	};

	// Historical keys renamed in older Sakura builds. Old values are loaded into the new key.
	const CvarRename kCvarRenames[] = {
		{ "legit_autoscope", "legit_fastzoom" },
	};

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
	};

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
}

void Sakura::Config::GetAll()
{
	List.clear();
	ConfigCount = 0;
	List.push_back(/*default.ini*/"default.ini");

	const std::string cd = Sakura::CheatDir;
	const std::string configDir = cd + /*\\configs\\*/"\\configs\\";

	try
	{
		// Check if the configs directory exists
		if (!std::filesystem::is_directory(configDir))
		{
			Sakura::Log::File(/*Config directory not found: %s*/"Config directory not found: %s", configDir.c_str());
			return;
		}

		for (const auto& p : std::filesystem::recursive_directory_iterator(configDir))
		{
			// Add any config files to the configs vector
			if (p.path().extension() != configExtension)
				continue;

			std::string temp = p.path().stem().string() + configExtension;

			// Skip over default.ini
			if (temp == /*default.ini*/"default.ini") continue;

			ConfigCount++;
			List.push_back(std::string(temp));
		}
	}
	catch (const std::filesystem::filesystem_error& e)
	{
		Sakura::Log::File(/*Filesystem error while getting configs: %s*/"Filesystem error while getting configs: %s", e.what());
	}
}

void Sakura::Config::GetDefault()
{
	const std::string cd = Sakura::CheatDir;

	try
	{
		for (const auto& p : std::filesystem::recursive_directory_iterator(cd + /*\\assets\\*/"\\assets\\"))
		{
			if (std::filesystem::is_regular_file(p) && p.path().filename() == /*config.sakura*/"config.sakura")
			{
				std::ifstream file(p.path());

				if (!file.is_open())
				{
					Sakura::Log::File(/*Failed to open file: %s*/"Failed to open file: %s", p.path().string().c_str());
					break;
				}

				std::string line;
				while (std::getline(file, line))
				{
					try
					{
						SelectedConfig = std::stoi(line);
						DefaultConfig = SelectedConfig;
					}
					catch (const std::invalid_argument& e)
					{
						Sakura::Log::File(/*Invalid argument while reading a default config load: %s*/"Invalid argument while reading a default config load: %s", e.what());
					}
					catch (const std::out_of_range& e)
					{
						Sakura::Log::File(/*Out of range while reading a default config load: %s*/"Out of range while reading a default config load: %s", e.what());
					}
				}

				file.close();
				break;
			}
		}
	}
	catch (const std::filesystem::filesystem_error& e)
	{
		Sakura::Log::File(/*Filesystem error while reading a default config load: %s*/"Filesystem error while reading a default config load: %s", e.what());
	}
}

void Sakura::Config::SaveDefault()
{
	const std::string cd = Sakura::CheatDir;
	const std::string configPath = cd + /*\\assets\\config.sakura*/"\\assets\\config.sakura";

	try
	{
		std::ofstream file(configPath);

		if (!file.is_open())
		{
			Sakura::Log::File(/*Failed to open file for writing: %s*/"Failed to open file for writing: %s", configPath.c_str());
			return;
		}

		file << SelectedConfig;
		file.close();
	}
	catch (const std::exception& e)
	{
		Sakura::Log::File(/*Error while saving default config: %s*/"Error while saving default config: %s", e.what());
	}
}

std::string Sakura::Config::GetCurrent()
{
	if (List.empty())
		return "default.ini";

	if (SelectedConfig < 0 || SelectedConfig >= (int)List.size())
	{
		Sakura::Log::File("Config index %i is out of range (%zu configs), falling back to default.ini", SelectedConfig, List.size());
		SelectedConfig = 0;
	}

	return List[SelectedConfig];
}

void Sakura::Config::Save(std::ofstream& ofs)
{
	ofs << "[" << kConfigSection << "]\n";
	ofs << kVersionKey << "=" << kConfigVersion << "\n\n";
	ofs << "[" << kCvarSection << "]\n";

	for (names.it_start(); names.it_running(); names.it_next())
	{
		Entry& r = entries[names.num];
		ofs << names.str << /*=*/"=" << *(float*)r.data << /*\n*/"\n";
	}
}

void Sakura::Config::Load()
{
	const std::string configPath = Sakura::File::GetSakuraDir(GetCurrent().c_str());
	if (configPath.empty())
		return;

	const int fileVersion = static_cast<int>(GetPrivateProfileIntA(kConfigSection, kVersionKey, 0, configPath.c_str()));
	if (fileVersion > kConfigVersion)
	{
		Sakura::Log::File("[config] '%s' uses newer version %d (supported %d); loading known keys",
			GetCurrent().c_str(), fileVersion, kConfigVersion);
	}
	else if (fileVersion < kConfigVersion)
	{
		Sakura::Log::File("[config] '%s' has version %d; migrating to version %d",
			GetCurrent().c_str(), fileVersion, kConfigVersion);
	}

	const std::unordered_map<std::string, std::string> fileValues = ReadCvarValues(configPath);
	std::unordered_set<std::string> knownCurrent;
	std::unordered_set<std::string> consumed;
	int loaded = 0;
	int defaulted = 0;
	int invalid = 0;
	int aliases = 0;

	for (names.it_start(); names.it_running(); names.it_next())
	{
		Entry& r = entries[names.num];
		const std::string currentName = ToLowerAscii(names.str);
		knownCurrent.insert(currentName);

		bool hasValue = false;
		std::string rawValue;

		auto it = fileValues.find(currentName);
		if (it != fileValues.end())
		{
			hasValue = true;
			rawValue = it->second;
		}
		else
		{
			for (const CvarRename& rename : kCvarRenames)
			{
				if (currentName != ToLowerAscii(rename.newName))
					continue;

				const std::string oldName = ToLowerAscii(rename.oldName);
				auto oldIt = fileValues.find(oldName);
				if (oldIt != fileValues.end())
				{
					hasValue = true;
					rawValue = oldIt->second;
					consumed.insert(oldName);
					aliases++;
					Sakura::Log::File("[config] migrated renamed cvar '%s' -> '%s'", rename.oldName, rename.newName);
					break;
				}
			}
		}

		if (!hasValue)
		{
			defaulted++;
			continue;
		}

		float value = 0.0f;
		if (!ParseFloatValue(rawValue, value))
		{
			invalid++;
			Sakura::Log::File("[config] invalid value for cvar '%s': '%s' (keeping default)", names.str, rawValue.c_str());
			continue;
		}

		*(float*)r.data = value;
		loaded++;
	}

	for (const CvarRename& rename : kCvarRenames)
	{
		const std::string oldName = ToLowerAscii(rename.oldName);
		if (fileValues.find(oldName) != fileValues.end())
			consumed.insert(oldName);
	}

	int ignored = 0;
	for (const auto& pair : fileValues)
	{
		const std::string& key = pair.first;
		if (knownCurrent.count(key) || consumed.count(key))
			continue;

		ignored++;
		if (IsRemovedCvar(key))
			Sakura::Log::File("[config] ignored removed cvar '%s'", key.c_str());
		else
			Sakura::Log::File("[config] ignored unknown cvar '%s'", key.c_str());
	}

	if (fileVersion < kConfigVersion)
	{
		// Migrate the legacy placeholder colours that were never applied to the menu.
		if (fabsf(cvar.visual_menu_combo_bg_color[0] - 0.4705f) < 0.002f &&
			fabsf(cvar.visual_menu_combo_bg_color[1] - 0.4705f) < 0.002f &&
			fabsf(cvar.visual_menu_combo_bg_color[2] - 0.4705f) < 0.002f)
		{
			cvar.visual_menu_combo_bg_color[0] = 0.125f;
			cvar.visual_menu_combo_bg_color[1] = 0.098f;
			cvar.visual_menu_combo_bg_color[2] = 0.149f;
			cvar.visual_menu_combo_bg_color[3] = 1.0f;
		}

		if (fabsf(cvar.visual_menu_slider_bg_color[0] - 0.0745f) < 0.002f &&
			fabsf(cvar.visual_menu_slider_bg_color[1] - 0.0862f) < 0.002f &&
			fabsf(cvar.visual_menu_slider_bg_color[2] - 0.1019f) < 0.002f)
		{
			cvar.visual_menu_slider_bg_color[0] = 0.290f;
			cvar.visual_menu_slider_bg_color[1] = 0.239f;
			cvar.visual_menu_slider_bg_color[2] = 0.322f;
			cvar.visual_menu_slider_bg_color[3] = 1.0f;
		}
	}

	Sakura::Log::File("[config] loaded '%s' (version %d): %d values, %d defaults, %d migrated, %d invalid, %d ignored",
		GetCurrent().c_str(), fileVersion, loaded, defaulted, aliases, invalid, ignored);
}

void Sakura::Cvar::Add(const char* name, void* data)
{
	int index = entries.size();
	Entry tmp = { data };
	entries.push_back(tmp);
	names.add(name, index);
}

void Sakura::Cvar::New(const char* cvarName, float &value, float defaultValue)
{
	Add(cvarName, &value);
	value = defaultValue;
}

void Sakura::File::Init()
{
	const std::string cd = Sakura::CheatDir;

	std::filesystem::create_directories(cd + /*\\assets\\*/"\\assets\\");
	std::filesystem::create_directories(cd + /*\\assets\\routes\\*/"\\assets\\routes\\");
	std::filesystem::create_directories(cd + /*\\configs\\*/"\\configs\\");
	std::filesystem::create_directories(cd + /*\\scripts\\*/"\\scripts\\");
}

bool Sakura::File::Exists(const char* filename)
{
	WIN32_FIND_DATA finddata;
	HANDLE handle = FindFirstFile(filename, &finddata);
	return (handle != INVALID_HANDLE_VALUE);
}

inline std::string Sakura::File::GetSakuraDir(const char* basename)
{
	if (!basename || !*basename || strstr(basename, "..") || strpbrk(basename, "\\/:*?\"<>|"))
	{
		Sakura::Log::File("Invalid config name: '%s'", basename ? basename : "(null)");
		return std::string();
	}

	return std::string(Sakura::CheatDir) + "\\configs\\" + basename;
}

void CVARlist::init()
{
	char str[256];

	Sakura::Cvar::New(/*rage_active*/"rage_active", cvar.rage_active);
	Sakura::Cvar::New(/*rage_wall*/"rage_wall", cvar.rage_wall);
	Sakura::Cvar::New(/*rage_fov*/"rage_fov", cvar.rage_fov, 45.0);
	Sakura::Cvar::New(/*rage_target_selection*/"rage_target_selection", cvar.rage_target_selection);
	Sakura::Cvar::New(/*rage_perfect_silent*/"rage_perfect_silent", cvar.rage_perfect_silent);
	Sakura::Cvar::New(/*rage_silent*/"rage_silent", cvar.rage_silent);
	Sakura::Cvar::New(/*rage_knife_attack*/"rage_knife_attack", cvar.rage_knife_attack, 1.0);
	Sakura::Cvar::New(/*rage_shield_attack*/"rage_shield_attack", cvar.rage_shield_attack);
	Sakura::Cvar::New(/*rage_nospread_method*/"rage_nospread_method", cvar.rage_nospread_method);
	Sakura::Cvar::New(/*rage_auto_fire*/"rage_auto_fire", cvar.rage_auto_fire);
	Sakura::Cvar::New(/*rage_auto_fire_key*/"rage_auto_fire_key", cvar.rage_auto_fire_key, -1.0);
	Sakura::Cvar::New(/*rage_team*/"rage_team", cvar.rage_team);
	Sakura::Cvar::New(/*rage_always_fire*/"rage_always_fire", cvar.rage_always_fire);
	Sakura::Cvar::New(/*rage_draw_aim*/"rage_draw_aim", cvar.rage_draw_aim, 1.0);
	Sakura::Cvar::New(/*rage_no_spread*/"rage_no_spread", cvar.rage_no_spread);
	Sakura::Cvar::New(/*rage_no_spread_visual*/"rage_no_spread_visual", cvar.rage_no_spread_visual);
	Sakura::Cvar::New(/*rage_no_spread_visual_strength*/"rage_no_spread_visual_strength", cvar.rage_no_spread_visual_strength, 1.0);
	Sakura::Cvar::New(/*rage_no_recoil*/"rage_no_recoil", cvar.rage_no_recoil);
	Sakura::Cvar::New(/*rage_tapping_mode*/"rage_tapping_mode", cvar.rage_tapping_mode);
	Sakura::Cvar::New(/*rage_antiaim_active*/"rage_antiaim_active", cvar.rage_antiaim_active);
	Sakura::Cvar::New(/*aim_id_mode*/"aim_id_mode", cvar.aim_id_mode, 1.0);

	for (size_t i = 1; i <= 30; ++i)
	{
		if (i == WEAPON_GLOCK || i == WEAPON_HEGRENADE || i == WEAPON_C4 || i == WEAPON_SMOKEGRENADE || i == WEAPON_FLASHBANG) continue;

		if (i == WEAPON_KNIFE)
		{
			sprintf(str, /*rage[%d].rage_hitbox*/"rage[%d].rage_hitbox", i);
			Sakura::Cvar::New(str, cvar.rage[i].rage_hitbox, 11.0);
			continue;
		}

		sprintf(str, /*legit[%d].active*/"legit[%d].active", i);
		Sakura::Cvar::New(str, cvar.legit[i].active);
		sprintf(str, /*legit[%d].speed*/"legit[%d].speed", i);
		Sakura::Cvar::New(str, cvar.legit[i].speed);
		sprintf(str, /*legit[%d].speed_scale_fov*/"legit[%d].speed_scale_fov", i);
		Sakura::Cvar::New(str, cvar.legit[i].speed_scale_fov);
		sprintf(str, /*legit[%d].reaction_time*/"legit[%d].reaction_time", i);
		Sakura::Cvar::New(str, cvar.legit[i].reaction_time);
		sprintf(str, /*legit[%d].humanize*/"legit[%d].humanize", i);
		Sakura::Cvar::New(str, cvar.legit[i].humanize);
		sprintf(str, /*legit[%d].recoil_compensation_pitch*/"legit[%d].recoil_compensation_pitch", i);
		Sakura::Cvar::New(str, cvar.legit[i].recoil_compensation_pitch);
		sprintf(str, /*legit[%d].recoil_compensation_yaw*/"legit[%d].recoil_compensation_yaw", i);
		Sakura::Cvar::New(str, cvar.legit[i].recoil_compensation_yaw);
		sprintf(str, /*legit[%d].recoil_compensation_after_shots_fired*/"legit[%d].recoil_compensation_after_shots_fired", i);
		Sakura::Cvar::New(str, cvar.legit[i].recoil_compensation_after_shots_fired);
		sprintf(str, /*legit[%d].recoil_compensation_fov*/"legit[%d].recoil_compensation_fov", i);
		Sakura::Cvar::New(str, cvar.legit[i].recoil_compensation_fov);
		sprintf(str, /*legit[%d].recoil_compensation_smooth*/"legit[%d].recoil_compensation_smooth", i);
		Sakura::Cvar::New(str, cvar.legit[i].recoil_compensation_smooth);
		sprintf(str, /*legit[%d].block_attack_after_kill*/"legit[%d].block_attack_after_kill", i);
		Sakura::Cvar::New(str, cvar.legit[i].block_attack_after_kill);
		sprintf(str, /*legit[%d].accuracy*/"legit[%d].accuracy", i);
		Sakura::Cvar::New(str, cvar.legit[i].accuracy);
		sprintf(str, /*legit[%d].hitbox*/"legit[%d].hitbox", i);
		Sakura::Cvar::New(str, cvar.legit[i].hitbox, 11.0);
		sprintf(str, /*legit[%d].perfect_silent_fov*/"legit[%d].perfect_silent_fov", i);
		Sakura::Cvar::New(str, cvar.legit[i].perfect_silent_fov);
		sprintf(str, /*legit[%d].perfect_silent_enable*/"legit[%d].perfect_silent_enable", i);
		Sakura::Cvar::New(str, cvar.legit[i].perfect_silent_enable);
		sprintf(str, /*legit[%d].perfect_silent_spread*/"legit[%d].perfect_silent_spread", i);
		Sakura::Cvar::New(str, cvar.legit[i].perfect_silent_spread);
		sprintf(str, "legit[%d].perfect_silent_draw_fov", i);
		Sakura::Cvar::New(str, cvar.legit[i].perfect_silent_draw_fov);
		sprintf(str, /*legit[%d].fov*/"legit[%d].fov", i);
		Sakura::Cvar::New(str, cvar.legit[i].fov, 5.0);
		sprintf(str, /*legit[%d].speed_in_attack*/"legit[%d].speed_in_attack", i);
		Sakura::Cvar::New(str, cvar.legit[i].speed_in_attack, 100.0);
		sprintf(str, /*legit[%d].trigger_active*/"legit[%d].trigger_active", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_active);
		sprintf(str, /*legit[%d].trigger_wall*/"legit[%d].trigger_wall", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_wall);
		sprintf(str, /*legit[%d].trigger_accuracy*/"legit[%d].trigger_accuracy", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_accuracy);
		sprintf(str, /*legit[%d].trigger_delay_shot*/"legit[%d].trigger_delay_shot", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_delay_shot);
		sprintf(str, /*legit[%d].trigger_shot_count*/"legit[%d].trigger_shot_count", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_shot_count, 1.0);
		sprintf(str, /*legit[%d].trigger_shot_type*/"legit[%d].trigger_shot_type", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_shot_type);
		sprintf(str, /*legit[%d].trigger_random_max*/"legit[%d].trigger_random_max", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_random_max, 3.0);
		sprintf(str, /*legit[%d].trigger_hitbox*/"legit[%d].trigger_hitbox", i);
		Sakura::Cvar::New(str, cvar.legit[i].trigger_hitbox, 11.0);

		sprintf(str, /*rage[%d].rage_delay_shot*/"rage[%d].rage_delay_shot", i);
		Sakura::Cvar::New(str, cvar.rage[i].rage_delay_shot);
		sprintf(str, /*rage[%d].rage_shot_count*/"rage[%d].rage_shot_count", i);
		Sakura::Cvar::New(str, cvar.rage[i].rage_shot_count, 1.0);
		sprintf(str, /*rage[%d].rage_shot_type*/"rage[%d].rage_shot_type", i);
		Sakura::Cvar::New(str, cvar.rage[i].rage_shot_type);
		sprintf(str, /*rage[%d].rage_random_max*/"rage[%d].rage_random_max", i);
		Sakura::Cvar::New(str, cvar.rage[i].rage_random_max, 3.0);
		sprintf(str, /*rage[%d].rage_hitbox*/"rage[%d].rage_hitbox", i);
		Sakura::Cvar::New(str, cvar.rage[i].rage_hitbox, 11.0);
	}

	Sakura::Cvar::New(/*legit_trigger_only_zoom*/"legit_trigger_only_zoom", cvar.legit_trigger_only_zoom);
	Sakura::Cvar::New(/*legit_trigger_team*/"legit_trigger_team", cvar.legit_trigger_team);
	Sakura::Cvar::New(/*legit_trigger_key*/"legit_trigger_key", cvar.legit_trigger_key, -1.0);
	Sakura::Cvar::New(/*legit_trigger_draw_aim*/"legit_trigger_draw_aim", cvar.legit_trigger_draw_aim, 1.0);
	Sakura::Cvar::New(/*legit_trigger_hull_trace*/"legit_trigger_hull_trace", cvar.legit_trigger_hull_trace, 0.0);
	Sakura::Cvar::New(/*legit_fastzoom*/"legit_fastzoom", cvar.legit_fastzoom);
	Sakura::Cvar::New(/*legit_team*/"legit_team", cvar.legit_team);
	Sakura::Cvar::New(/*legit_key*/"legit_key", cvar.legit_key, -1.0);
	Sakura::Cvar::New(/*legit_draw_aim*/"legit_draw_aim", cvar.legit_draw_aim, 1.0);
	Sakura::Cvar::New(/*legit_flashcheck*/"legit_flashcheck", cvar.legit_flashcheck);
	Sakura::Cvar::New(/*legit_flashcheck_percentage*/"legit_flashcheck_percentage", cvar.legit_flashcheck_percentage, 50.0);
	Sakura::Cvar::New(/*legit_demochecker_bypass*/"legit_demochecker_bypass", cvar.legit_demochecker_bypass);

	Sakura::Cvar::New(/*menu_legit_global_section*/"menu_legit_global_section", cvar.menu_legit_global_section);
	Sakura::Cvar::New(/*menu_legit_sub_section*/"menu_legit_sub_section", cvar.menu_legit_sub_section);
	Sakura::Cvar::New(/*menu_rage_global_section*/"menu_rage_global_section", cvar.menu_rage_global_section);
	Sakura::Cvar::New(/*menu_rage_sub_section*/"menu_rage_sub_section", cvar.menu_rage_sub_section);
	
	Sakura::Cvar::New(/*knifebot_active*/"knifebot_active", cvar.knifebot_active);
	Sakura::Cvar::New(/*knifebot_attack*/"knifebot_attack", cvar.knifebot_attack, 1.0);
	Sakura::Cvar::New(/*knifebot_attack_distance*/"knifebot_attack_distance", cvar.knifebot_attack_distance, 72.0);
	Sakura::Cvar::New(/*knifebot_attack2_distance*/"knifebot_attack2_distance", cvar.knifebot_attack2_distance, 64.0);
	Sakura::Cvar::New(/*knifebot_silent*/"knifebot_silent", cvar.knifebot_silent);
	Sakura::Cvar::New(/*knifebot_perfect_silent*/"knifebot_perfect_silent", cvar.knifebot_perfect_silent);
	Sakura::Cvar::New(/*knifebot_fov*/"knifebot_fov", cvar.knifebot_fov, 45.0);
	Sakura::Cvar::New(/*knifebot_team*/"knifebot_team", cvar.knifebot_team);
	Sakura::Cvar::New(/*knifebot_draw_aim*/"knifebot_draw_aim", cvar.knifebot_draw_aim, 1.0);
	Sakura::Cvar::New(/*knifebot_hitbox*/"knifebot_hitbox", cvar.knifebot_hitbox, 11.0);
	
	Sakura::Cvar::New(/*bypass_trace_rage*/"bypass_trace_rage", cvar.bypass_trace_rage, 1.0);
	Sakura::Cvar::New(/*bypass_trace_legit*/"bypass_trace_legit", cvar.bypass_trace_legit, 1.0);
	Sakura::Cvar::New(/*bypass_trace_trigger*/"bypass_trace_trigger", cvar.bypass_trace_trigger, 1.0);
	Sakura::Cvar::New(/*bypass_trace_knife*/"bypass_trace_knife", cvar.bypass_trace_knife, 1.0);
	
	Sakura::Cvar::New(/*aa_pitch*/"aa_pitch", cvar.aa_pitch);
	Sakura::Cvar::New(/*aa_edge*/"aa_edge", cvar.aa_edge);
	Sakura::Cvar::New(/*aa_yaw*/"aa_yaw", cvar.aa_yaw);
	Sakura::Cvar::New(/*aa_yaw_static*/"aa_yaw_static", cvar.aa_yaw_static);
	Sakura::Cvar::New(/*aa_yaw_while_running*/"aa_yaw_while_running", cvar.aa_yaw_while_running);
	Sakura::Cvar::New(/*aa_yaw_jitter_custom*/"aa_yaw_jitter_custom", cvar.aa_yaw_jitter_custom);
	Sakura::Cvar::New(/*aa_yaw_jitter_angle*/"aa_yaw_jitter_angle", cvar.aa_yaw_jitter_angle);
	Sakura::Cvar::New(/*aa_yaw_jitter_much*/"aa_yaw_jitter_much", cvar.aa_yaw_jitter_much);
	Sakura::Cvar::New(/*aa_roll*/"aa_roll", cvar.aa_roll);
	Sakura::Cvar::New(/*aa_roll_active*/"aa_roll_active", cvar.aa_roll_active);
	Sakura::Cvar::New(/*aa_roll_static*/"aa_roll_static", cvar.aa_roll_static);
	Sakura::Cvar::New(/*aa_roll_while_running*/"aa_roll_while_running", cvar.aa_roll_while_running);
	
	Sakura::Cvar::New(/*fakelag_active*/"fakelag_active", cvar.fakelag_active);
	Sakura::Cvar::New(/*fakelag_while_shooting*/"fakelag_while_shooting", cvar.fakelag_while_shooting);
	Sakura::Cvar::New(/*fakelag_move*/"fakelag_move", cvar.fakelag_move, 2.0);
	Sakura::Cvar::New(/*fakelag_type*/"fakelag_type", cvar.fakelag_type, 2.0);
	Sakura::Cvar::New(/*fakelag_limit*/"fakelag_limit", cvar.fakelag_limit);
	Sakura::Cvar::New(/*fakelag_variance*/"fakelag_variance", cvar.fakelag_variance);
	
	Sakura::Cvar::New(/*speedhack_active*/"speedhack_active", cvar.speedhack_active);
	Sakura::Cvar::New(/*speedhack_speed*/"speedhack_speed", cvar.speedhack_speed, 64.0);
	
	Sakura::Cvar::New(/*antiss_active*/"antiss_active", cvar.antiss_active);
	Sakura::Cvar::New(/*antiss_minmodels*/"antiss_minmodels", cvar.antiss_minmodels);
	
	Sakura::Cvar::New(/*misc_wav_speed*/"misc_wav_speed", cvar.misc_wav_speed, 1.0);
	Sakura::Cvar::New(/*misc_thirdperson_key*/"misc_thirdperson_key", cvar.misc_thirdperson_key, -1.0);
	Sakura::Cvar::New(/*misc_namestealer*/"misc_namestealer", cvar.misc_namestealer);
	Sakura::Cvar::New(/*misc_namestealer_time*/"misc_namestealer_time", cvar.misc_namestealer_time, 5.0);
	Sakura::Cvar::New(/*misc_namestealer_playerlist*/"misc_namestealer_playerlist", cvar.misc_namestealer_playerlist);
	Sakura::Cvar::New(/*misc_namestealer_specs*/"misc_namestealer_specs", cvar.misc_namestealer_specs);
	Sakura::Cvar::New(/*misc_chatspammer*/"misc_chatspammer", cvar.misc_chatspammer);
	Sakura::Cvar::New(/*misc_chatspammer_time*/"misc_chatspammer_time", cvar.misc_chatspammer_time, 5.0);
	Sakura::Cvar::New(/*misc_fire_sounds*/"misc_fire_sounds", cvar.misc_fire_sounds);
	Sakura::Cvar::New(/*misc_fire_sounds_volume*/"misc_fire_sounds_volume", cvar.misc_fire_sounds_volume, 0.2);
	Sakura::Cvar::New(/*misc_fire_sounds_pitch*/"misc_fire_sounds_pitch", cvar.misc_fire_sounds_pitch, 100.0);
	Sakura::Cvar::New(/*misc_block_motd*/"misc_block_motd", cvar.misc_block_motd);
	Sakura::Cvar::New(/*misc_skipframes*/"misc_skipframes", cvar.misc_skipframes);
	Sakura::Cvar::New(/*misc_skipframes_count*/"misc_skipframes_count", cvar.misc_skipframes_count);
	Sakura::Cvar::New(/*misc_fakelatency*/"misc_fakelatency", cvar.misc_fakelatency);
	Sakura::Cvar::New(/*misc_fakelatency_amount*/"misc_fakelatency_amount", cvar.misc_fakelatency_amount, 50.0);
	Sakura::Cvar::New(/*misc_backtrack_chams*/"misc_backtrack_chams", cvar.misc_backtrack_chams);
	Sakura::Cvar::New(/*misc_backtrack_wireframe*/"misc_backtrack_wireframe", cvar.misc_backtrack_wireframe);
	Sakura::Cvar::New(/*misc_backtrack_wireframe_mode*/"misc_backtrack_wireframe_mode", cvar.misc_backtrack_wireframe_mode);
	Sakura::Cvar::New(/*misc_backtrack_chams_color[0]*/"misc_backtrack_chams_color[0]", cvar.misc_backtrack_chams_color[0], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_chams_color[1]*/"misc_backtrack_chams_color[1]", cvar.misc_backtrack_chams_color[1], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_chams_color[2]*/"misc_backtrack_chams_color[2]", cvar.misc_backtrack_chams_color[2], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_chams_color[3]*/"misc_backtrack_chams_color[3]", cvar.misc_backtrack_chams_color[3], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_light*/"misc_backtrack_light", cvar.misc_backtrack_light);
	Sakura::Cvar::New(/*misc_backtrack_light_color[0]*/"misc_backtrack_light_color[0]", cvar.misc_backtrack_light_color[0], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_light_color[1]*/"misc_backtrack_light_color[1]", cvar.misc_backtrack_light_color[1], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_light_color[2]*/"misc_backtrack_light_color[2]", cvar.misc_backtrack_light_color[2], 1.0);
	Sakura::Cvar::New(/*misc_backtrack_light_color[3]*/"misc_backtrack_light_color[3]", cvar.misc_backtrack_light_color[3], 1.0);
	Sakura::Cvar::New(/*misc_fastswitch*/"misc_fastswitch", cvar.misc_fastswitch);
	//Sakura::Cvar::New(/*misc_fastswitch_delay*/"misc_fastswitch_delay", cvar.misc_fastswitch_delay, 100.0);
	
	Sakura::Cvar::New(/*misc_auto_config_save*/"misc_auto_config_save", cvar.misc_auto_config_save, 1.0);
	
	Sakura::Cvar::New(/*notifications_enable*/"notifications_enable", cvar.notifications_enable, 1.0);
	Sakura::Cvar::New(/*notifications_text_only*/"notifications_text_only", cvar.notifications_text_only);
	Sakura::Cvar::New(/*notifications_fade*/"notifications_fade", cvar.notifications_fade, 200.0);
	Sakura::Cvar::New(/*notifications_x*/"notifications_x", cvar.notifications_x, 5.0);
	Sakura::Cvar::New(/*notifications_y*/"notifications_y", cvar.notifications_y, 5.0);
	Sakura::Cvar::New(/*notifications_text_color[0]*/"notifications_text_color[0]", cvar.notifications_text_color[0], 1.0);
	Sakura::Cvar::New(/*notifications_text_color[1]*/"notifications_text_color[1]", cvar.notifications_text_color[1], 1.0);
	Sakura::Cvar::New(/*notifications_text_color[2]*/"notifications_text_color[2]", cvar.notifications_text_color[2], 1.0);
	Sakura::Cvar::New(/*notifications_text_color[3]*/"notifications_text_color[3]", cvar.notifications_text_color[3]);
	Sakura::Cvar::New(/*notifications_bg_color[0]*/"notifications_bg_color[0]", cvar.notifications_bg_color[0], 0.2);
	Sakura::Cvar::New(/*notifications_bg_color[1]*/"notifications_bg_color[1]", cvar.notifications_bg_color[1], 0.2);
	Sakura::Cvar::New(/*notifications_bg_color[2]*/"notifications_bg_color[2]", cvar.notifications_bg_color[2], 0.2);
	Sakura::Cvar::New(/*notifications_bg_color[3]*/"notifications_bg_color[3]", cvar.notifications_bg_color[3]);
	Sakura::Cvar::New(/*notifications_bg_time_color[0]*/"notifications_bg_time_color[0]", cvar.notifications_bg_time_color[0], 1.0);
	Sakura::Cvar::New(/*notifications_bg_time_color[1]*/"notifications_bg_time_color[1]", cvar.notifications_bg_time_color[1], 1.0);
	Sakura::Cvar::New(/*notifications_bg_time_color[2]*/"notifications_bg_time_color[2]", cvar.notifications_bg_time_color[2], 1.0);
	Sakura::Cvar::New(/*notifications_bg_time_color[3]*/"notifications_bg_time_color[3]", cvar.notifications_bg_time_color[3]);

	Sakura::Cvar::New(/*kz_strafe_psilent*/"kz_strafe_psilent", cvar.kz_strafe_psilent);
	Sakura::Cvar::New(/*kz_strafe*/"kz_strafe", cvar.kz_strafe);
	Sakura::Cvar::New(/*kz_fast_run*/"kz_fast_run", cvar.kz_fast_run);
	Sakura::Cvar::New(/*kz_ground_strafe*/"kz_ground_strafe", cvar.kz_ground_strafe);
	Sakura::Cvar::New(/*kz_bhop*/"kz_bhop", cvar.kz_bhop);
	Sakura::Cvar::New(/*kz_bhop_frames_on_ground*/"kz_bhop_frames_on_ground", cvar.kz_bhop_frames_on_ground);
	Sakura::Cvar::New(/*kz_bhop_ideal_percentage*/"kz_bhop_ideal_percentage", cvar.kz_bhop_ideal_percentage, 50.0);
	Sakura::Cvar::New(/*kz_jump_bug*/"kz_jump_bug", cvar.kz_jump_bug);
	Sakura::Cvar::New(/*kz_jump_bug_auto*/"kz_jump_bug_auto", cvar.kz_jump_bug_auto);
	Sakura::Cvar::New(/*kz_show_kz*/"kz_show_kz", cvar.kz_show_kz);
	Sakura::Cvar::New(/*kz_display_time*/"kz_display_time", cvar.kz_display_time, 10.0);
	Sakura::Cvar::New(/*kz_strafe_key*/"kz_strafe_key", cvar.kz_strafe_key, -1.0);
	Sakura::Cvar::New(/*kz_fastrun_key*/"kz_fastrun_key", cvar.kz_fastrun_key, -1.0);
	Sakura::Cvar::New(/*kz_ground_strafe_key*/"kz_ground_strafe_key", cvar.kz_ground_strafe_key, -1.0);
	Sakura::Cvar::New(/*kz_bhop_key*/"kz_bhop_key", cvar.kz_bhop_key, -1.0);
	Sakura::Cvar::New(/*kz_jumpbug_key*/"kz_jumpbug_key", cvar.kz_jumpbug_key, -1.0);
	Sakura::Cvar::New(/*kz_strafe_toggle_key*/"kz_strafe_toggle_key", cvar.kz_strafe_toggle_key, -1.0);
	Sakura::Cvar::New(/*kz_sgs*/"kz_sgs", cvar.kz_sgs);
	Sakura::Cvar::New(/*kz_sgs_ground_origin*/"kz_sgs_ground_origin", cvar.kz_sgs_ground_origin, 1.0);
	
	Sakura::Cvar::New(/*route_activate*/"route_activate", cvar.route_activate);
	Sakura::Cvar::New(/*route_mode*/"route_mode", cvar.route_mode, 1.0);
	Sakura::Cvar::New(/*route_auto*/"route_auto", cvar.route_auto);
	Sakura::Cvar::New(/*route_jump*/"route_jump", cvar.route_jump, 1.0);
	Sakura::Cvar::New(/*route_jump_step*/"route_jump_step", cvar.route_jump_step, 2.0);
	Sakura::Cvar::New(/*route_direction*/"route_direction", cvar.route_direction, 1.0);
	Sakura::Cvar::New(/*route_direction_step*/"route_direction_step", cvar.route_direction_step, 4.0);
	Sakura::Cvar::New(/*route_draw_visual*/"route_draw_visual", cvar.route_draw_visual);
	Sakura::Cvar::New(/*route_draw*/"route_draw", cvar.route_draw, 1.0);
	Sakura::Cvar::New(/*route_rush_key*/"route_rush_key", cvar.route_rush_key, -1.0);
	Sakura::Cvar::New(/*route_line_color[0]*/"route_line_color[0]", cvar.route_line_color[0], 1.0);
	Sakura::Cvar::New(/*route_line_color[1]*/"route_line_color[1]", cvar.route_line_color[1], 1.0);
	Sakura::Cvar::New(/*route_line_color[2]*/"route_line_color[2]", cvar.route_line_color[2], 1.0);
	Sakura::Cvar::New(/*route_line_color[3]*/"route_line_color[3]", cvar.route_line_color[3], 1.0);
	Sakura::Cvar::New(/*route_point_color[0]*/"route_point_color[0]", cvar.route_point_color[0], 1.0);
	Sakura::Cvar::New(/*route_point_color[1]*/"route_point_color[1]", cvar.route_point_color[1], 1.0);
	Sakura::Cvar::New(/*route_point_color[2]*/"route_point_color[2]", cvar.route_point_color[2], 1.0);
	Sakura::Cvar::New(/*route_point_color[3]*/"route_point_color[3]", cvar.route_point_color[3], 1.0);
	
	Sakura::Cvar::New(/*visual_model_hitbox*/"visual_model_hitbox", cvar.visual_model_hitbox);
	Sakura::Cvar::New(/*visual_name*/"visual_name", cvar.visual_name);
	Sakura::Cvar::New(/*visual_name_world*/"visual_name_world", cvar.visual_name_world);
	Sakura::Cvar::New(/*visual_model*/"visual_model", cvar.visual_model);
	Sakura::Cvar::New(/*visual_model_world*/"visual_model_world", cvar.visual_model_world);
	Sakura::Cvar::New(/*visual_weapon*/"visual_weapon", cvar.visual_weapon);
	Sakura::Cvar::New(/*visual_reload_bar*/"visual_reload_bar", cvar.visual_reload_bar);
	Sakura::Cvar::New(/*visual_box*/"visual_box", cvar.visual_box);
	Sakura::Cvar::New(/*visual_box_color_ct[0]*/"visual_box_color_ct[0]", cvar.visual_box_color_ct[0]);
	Sakura::Cvar::New(/*visual_box_color_ct[1]*/"visual_box_color_ct[1]", cvar.visual_box_color_ct[1]);
	Sakura::Cvar::New(/*visual_box_color_ct[2]*/"visual_box_color_ct[2]", cvar.visual_box_color_ct[2], 1.0);
	Sakura::Cvar::New(/*visual_box_color_ct[3]*/"visual_box_color_ct[3]", cvar.visual_box_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_box_color_tt[0]*/"visual_box_color_tt[0]", cvar.visual_box_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_box_color_tt[1]*/"visual_box_color_tt[1]", cvar.visual_box_color_tt[1]);
	Sakura::Cvar::New(/*visual_box_color_tt[2]*/"visual_box_color_tt[2]", cvar.visual_box_color_tt[2]);
	Sakura::Cvar::New(/*visual_box_color_tt[3]*/"visual_box_color_tt[3]", cvar.visual_box_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_box_draw*/"visual_box_draw", cvar.visual_box_draw);
	Sakura::Cvar::New(/*visual_box_world*/"visual_box_world", cvar.visual_box_world);
	Sakura::Cvar::New(/*visual_box_type*/"visual_box_type", cvar.visual_box_type);
	Sakura::Cvar::New(/*visual_box_static*/"visual_box_static", cvar.visual_box_static, 0.0);
	Sakura::Cvar::New(/*visual_box_fill*/"visual_box_fill", cvar.visual_box_fill);
	Sakura::Cvar::New(/*visual_health*/"visual_health", cvar.visual_health);
	Sakura::Cvar::New(/*visual_visual_team*/"visual_visual_team", cvar.visual_visual_team);
	Sakura::Cvar::New(/*visual_sound_steps*/"visual_sound_steps", cvar.visual_sound_steps);
	Sakura::Cvar::New(/*visual_sound_steps_segments*/"visual_sound_steps_segments", cvar.visual_sound_steps_segments, 15.0);
	Sakura::Cvar::New(/*visual_sound_steps_segment_thickness*/"visual_sound_steps_segment_thickness", cvar.visual_sound_steps_segment_thickness, 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_radius*/"visual_sound_steps_radius", cvar.visual_sound_steps_radius, 13.0);
	Sakura::Cvar::New(/*visual_sound_steps_color[0]*/"visual_sound_steps_color[0]", cvar.visual_sound_steps_color[0]);
	Sakura::Cvar::New(/*visual_sound_steps_color[1]*/"visual_sound_steps_color[1]", cvar.visual_sound_steps_color[1], 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_color[2]*/"visual_sound_steps_color[2]", cvar.visual_sound_steps_color[2]);
	Sakura::Cvar::New(/*visual_sound_steps_color[3]*/"visual_sound_steps_color[3]", cvar.visual_sound_steps_color[3], 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_color_tt[0]*/"visual_sound_steps_color_tt[0]", cvar.visual_sound_steps_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_color_tt[1]*/"visual_sound_steps_color_tt[1]", cvar.visual_sound_steps_color_tt[1]);
	Sakura::Cvar::New(/*visual_sound_steps_color_tt[2]*/"visual_sound_steps_color_tt[2]", cvar.visual_sound_steps_color_tt[2]);
	Sakura::Cvar::New(/*visual_sound_steps_color_tt[3]*/"visual_sound_steps_color_tt[3]", cvar.visual_sound_steps_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_color_ct[0]*/"visual_sound_steps_color_ct[0]", cvar.visual_sound_steps_color_ct[0]);
	Sakura::Cvar::New(/*visual_sound_steps_color_ct[1]*/"visual_sound_steps_color_ct[1]", cvar.visual_sound_steps_color_ct[1]);
	Sakura::Cvar::New(/*visual_sound_steps_color_ct[2]*/"visual_sound_steps_color_ct[2]", cvar.visual_sound_steps_color_ct[2], 1.0);
	Sakura::Cvar::New(/*visual_sound_steps_color_ct[3]*/"visual_sound_steps_color_ct[3]", cvar.visual_sound_steps_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_idhook_only*/"visual_idhook_only", cvar.visual_idhook_only);
	Sakura::Cvar::New(/*visual_noflash_enable*/"visual_noflash_enable", cvar.visual_noflash_enable);
	Sakura::Cvar::New(/*visual_chase_cam*/"visual_chase_cam", cvar.visual_chase_cam);
	Sakura::Cvar::New(/*visual_chase_back*/"visual_chase_back", cvar.visual_chase_back, 100.0);
	Sakura::Cvar::New(/*visual_chase_up*/"visual_chase_up", cvar.visual_chase_up, 16.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory*/"visual_grenade_trajectory", cvar.visual_grenade_trajectory);
	Sakura::Cvar::New(/*visual_grenade_trajectory_point_color[0]*/"visual_grenade_trajectory_point_color[0]", cvar.visual_grenade_trajectory_point_color[0], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_point_color[1]*/"visual_grenade_trajectory_point_color[1]", cvar.visual_grenade_trajectory_point_color[1], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_point_color[2]*/"visual_grenade_trajectory_point_color[2]", cvar.visual_grenade_trajectory_point_color[2], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_point_color[3]*/"visual_grenade_trajectory_point_color[3]", cvar.visual_grenade_trajectory_point_color[3], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_line_color[0]*/"visual_grenade_trajectory_line_color[0]", cvar.visual_grenade_trajectory_line_color[0], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_line_color[1]*/"visual_grenade_trajectory_line_color[1]", cvar.visual_grenade_trajectory_line_color[1], 1.0);
	Sakura::Cvar::New(/*visual_grenade_trajectory_line_color[2]*/"visual_grenade_trajectory_line_color[2]", cvar.visual_grenade_trajectory_line_color[2]);
	Sakura::Cvar::New(/*visual_grenade_trajectory_line_color[3]*/"visual_grenade_trajectory_line_color[3]", cvar.visual_grenade_trajectory_line_color[3], 1.0);
	Sakura::Cvar::New(/*visual_crosshair*/"visual_crosshair", cvar.visual_crosshair);
	Sakura::Cvar::New(/*visual_crosshair_color[0]*/"visual_crosshair_color[0]", cvar.visual_crosshair_color[0]);
	Sakura::Cvar::New(/*visual_crosshair_color[1]*/"visual_crosshair_color[1]", cvar.visual_crosshair_color[1], 1.0);
	Sakura::Cvar::New(/*visual_crosshair_color[2]*/"visual_crosshair_color[2]", cvar.visual_crosshair_color[2]);
	Sakura::Cvar::New(/*visual_crosshair_color[3]*/"visual_crosshair_color[3]", cvar.visual_crosshair_color[3], 1.0);
	Sakura::Cvar::New(/*visual_vip*/"visual_vip", cvar.visual_vip);
	Sakura::Cvar::New(/*visual_weapon_local*/"visual_weapon_local", cvar.visual_weapon_local);
	Sakura::Cvar::New(/*visual_weapon_noanim*/"visual_weapon_noanim", cvar.visual_weapon_noanim);
	Sakura::Cvar::New(/*visual_lightmap*/"visual_lightmap", cvar.visual_lightmap);
	Sakura::Cvar::New(/*visual_lightmap_color[0]*/"visual_lightmap_color[0]", cvar.visual_lightmap_color[0], 1.0);
	Sakura::Cvar::New(/*visual_lightmap_color[1]*/"visual_lightmap_color[1]", cvar.visual_lightmap_color[1], 1.0);
	Sakura::Cvar::New(/*visual_lightmap_color[2]*/"visual_lightmap_color[2]", cvar.visual_lightmap_color[2], 1.0);
	Sakura::Cvar::New(/*visual_sky*/"visual_sky", cvar.visual_sky);
	Sakura::Cvar::New(/*visual_skins_player*/"visual_skins_player", cvar.visual_skins_player);
	Sakura::Cvar::New(/*visual_skins_player_weapon*/"visual_skins_player_weapon", cvar.visual_skins_player_weapon);
	Sakura::Cvar::New(/*visual_skins_player_backweapon*/"visual_skins_player_backweapon", cvar.visual_skins_player_backweapon);
	Sakura::Cvar::New(/*visual_skins_backpack*/"visual_skins_backpack", cvar.visual_skins_backpack);
	Sakura::Cvar::New(/*visual_skins_thighpack*/"visual_skins_thighpack", cvar.visual_skins_thighpack);
	Sakura::Cvar::New(/*visual_skins_viewmodel*/"visual_skins_viewmodel", cvar.visual_skins_viewmodel);
	Sakura::Cvar::New(/*visual_skins_viewmodel_color[0]*/"visual_skins_viewmodel_color[0]", cvar.visual_skins_viewmodel_color[0], 1.0);
	Sakura::Cvar::New(/*visual_skins_viewmodel_color[1]*/"visual_skins_viewmodel_color[1]", cvar.visual_skins_viewmodel_color[1], 1.0);
	Sakura::Cvar::New(/*visual_skins_viewmodel_color[2]*/"visual_skins_viewmodel_color[2]", cvar.visual_skins_viewmodel_color[2], 0.5);
	Sakura::Cvar::New(/*visual_skins_viewmodel_color[3]*/"visual_skins_viewmodel_color[3]", cvar.visual_skins_viewmodel_color[3], 1.0);
	Sakura::Cvar::New(/*visual_skins_viewmodel_hands*/"visual_skins_viewmodel_hands", cvar.visual_skins_viewmodel_hands);
	Sakura::Cvar::New(/*visual_skins_viewmodel_nohands*/"visual_skins_viewmodel_nohands", cvar.visual_skins_viewmodel_nohands);
	Sakura::Cvar::New(/*visual_skins_world*/"visual_skins_world", cvar.visual_skins_world);
	Sakura::Cvar::New(/*visual_skins_bullet_shell*/"visual_skins_bullet_shell", cvar.visual_skins_bullet_shell);
	Sakura::Cvar::New(/*visual_skins_wall*/"visual_skins_wall", cvar.visual_skins_wall);
	Sakura::Cvar::New(/*visual_skins_chicken*/"visual_skins_chicken", cvar.visual_skins_chicken);
	Sakura::Cvar::New(/*visual_viewmodel_fov*/"visual_viewmodel_fov", cvar.visual_viewmodel_fov);
	Sakura::Cvar::New(/*visual_lambert*/"visual_lambert", cvar.visual_lambert);
	Sakura::Cvar::New(/*visual_lambert_color_tt[0]*/"visual_lambert_color_tt[0]", cvar.visual_lambert_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_lambert_color_tt[1]*/"visual_lambert_color_tt[1]", cvar.visual_lambert_color_tt[1]);
	Sakura::Cvar::New(/*visual_lambert_color_tt[2]*/"visual_lambert_color_tt[2]", cvar.visual_lambert_color_tt[2]);
	Sakura::Cvar::New(/*visual_lambert_color_tt[3]*/"visual_lambert_color_tt[3]", cvar.visual_lambert_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_lambert_color_ct[0]*/"visual_lambert_color_ct[0]", cvar.visual_lambert_color_ct[0]);
	Sakura::Cvar::New(/*visual_lambert_color_ct[1]*/"visual_lambert_color_ct[1]", cvar.visual_lambert_color_ct[1]);
	Sakura::Cvar::New(/*visual_lambert_color_ct[2]*/"visual_lambert_color_ct[2]", cvar.visual_lambert_color_ct[2], 1.0);
	Sakura::Cvar::New(/*visual_lambert_color_ct[3]*/"visual_lambert_color_ct[3]", cvar.visual_lambert_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_lambert_local*/"visual_lambert_local", cvar.visual_lambert_local);
	Sakura::Cvar::New(/*visual_lambert_color_local[0]*/"visual_lambert_color_local[0]", cvar.visual_lambert_color_local[0]);
	Sakura::Cvar::New(/*visual_lambert_color_local[1]*/"visual_lambert_color_local[1]", cvar.visual_lambert_color_local[1], 1.0);
	Sakura::Cvar::New(/*visual_lambert_color_local[2]*/"visual_lambert_color_local[2]", cvar.visual_lambert_color_local[2]);
	Sakura::Cvar::New(/*visual_lambert_color_local[3]*/"visual_lambert_color_local[3]", cvar.visual_lambert_color_local[3], 1.0);
	Sakura::Cvar::New(/*visual_lambert_world*/"visual_lambert_world", cvar.visual_lambert_world);
	Sakura::Cvar::New(/*visual_lambert_world_color[0]*/"visual_lambert_world_color[0]", cvar.visual_lambert_world_color[0], 1.0);
	Sakura::Cvar::New(/*visual_lambert_world_color[1]*/"visual_lambert_world_color[1]", cvar.visual_lambert_world_color[1], 1.0);
	Sakura::Cvar::New(/*visual_lambert_world_color[2]*/"visual_lambert_world_color[2]", cvar.visual_lambert_world_color[2], 1.0);
	Sakura::Cvar::New(/*visual_lambert_world_color[3]*/"visual_lambert_world_color[3]", cvar.visual_lambert_world_color[3], 1.0);
	Sakura::Cvar::New(/*visual_lambert_viewmodel*/"visual_lambert_viewmodel", cvar.visual_lambert_viewmodel);
	Sakura::Cvar::New(/*visual_lambert_viewmodel_color[0]*/"visual_lambert_viewmodel_color[0]", cvar.visual_lambert_viewmodel_color[0]);
	Sakura::Cvar::New(/*visual_lambert_viewmodel_color[1]*/"visual_lambert_viewmodel_color[1]", cvar.visual_lambert_viewmodel_color[1], 1.0);
	Sakura::Cvar::New(/*visual_lambert_viewmodel_color[2]*/"visual_lambert_viewmodel_color[2]", cvar.visual_lambert_viewmodel_color[2]);
	Sakura::Cvar::New(/*visual_lambert_viewmodel_color[3]*/"visual_lambert_viewmodel_color[3]", cvar.visual_lambert_viewmodel_color[3], 1.0);
	Sakura::Cvar::New(/*visual_tg_type*/"visual_tg_type", cvar.visual_tg_type);
	Sakura::Cvar::New(/*visual_draw_fov*/"visual_draw_fov", cvar.visual_draw_fov);
	Sakura::Cvar::New(/*visual_draw_fov_color[0]*/"visual_draw_fov_color[0]", cvar.visual_draw_fov_color[0], 1.0);
	Sakura::Cvar::New(/*visual_draw_fov_color[1]*/"visual_draw_fov_color[1]", cvar.visual_draw_fov_color[1], 1.0);
	Sakura::Cvar::New(/*visual_draw_fov_color[2]*/"visual_draw_fov_color[2]", cvar.visual_draw_fov_color[2], 1.0);
	Sakura::Cvar::New(/*visual_draw_fov_color[3]*/"visual_draw_fov_color[3]", cvar.visual_draw_fov_color[3], 1.0);
	Sakura::Cvar::New(/*visual_noflash_color[0]*/"visual_noflash_color[0]", cvar.visual_noflash_color[0]);
	Sakura::Cvar::New(/*visual_noflash_color[1]*/"visual_noflash_color[1]", cvar.visual_noflash_color[1]);
	Sakura::Cvar::New(/*visual_noflash_color[2]*/"visual_noflash_color[2]", cvar.visual_noflash_color[2], 1.0);
	Sakura::Cvar::New(/*visual_noflash_color[3]*/"visual_noflash_color[3]", cvar.visual_noflash_color[3], 0.5);
	Sakura::Cvar::New(/*visual_lines*/"visual_lines", cvar.visual_lines);
	Sakura::Cvar::New(/*visual_lines_thickness*/"visual_lines_thickness", cvar.visual_lines_thickness, 1.0);
	Sakura::Cvar::New(/*visual_lines_color_tt[0]*/"visual_lines_color_tt[0]", cvar.visual_lines_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_lines_color_tt[1]*/"visual_lines_color_tt[1]", cvar.visual_lines_color_tt[1]);
	Sakura::Cvar::New(/*visual_lines_color_tt[2]*/"visual_lines_color_tt[2]", cvar.visual_lines_color_tt[2]);
	Sakura::Cvar::New(/*visual_lines_color_tt[3]*/"visual_lines_color_tt[3]", cvar.visual_lines_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_lines_color_ct[0]*/"visual_lines_color_ct[0]", cvar.visual_lines_color_ct[0], 1.0);
	Sakura::Cvar::New(/*visual_lines_color_ct[1]*/"visual_lines_color_ct[1]", cvar.visual_lines_color_ct[1]);
	Sakura::Cvar::New(/*visual_lines_color_ct[2]*/"visual_lines_color_ct[2]", cvar.visual_lines_color_ct[2]);
	Sakura::Cvar::New(/*visual_lines_color_ct[3]*/"visual_lines_color_ct[3]", cvar.visual_lines_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_hud_clear*/"visual_hud_clear", cvar.visual_hud_clear);
	Sakura::Cvar::New(/*visual_bullet_trace*/"visual_bullet_trace", cvar.visual_bullet_trace);
	Sakura::Cvar::New(/*visual_bullet_trace_local*/"visual_bullet_trace_local", cvar.visual_bullet_trace_local);
	Sakura::Cvar::New(/*visual_bullet_trace_local_thickness*/"visual_bullet_trace_local_thickness", cvar.visual_bullet_trace_local_thickness, 0.4);
	Sakura::Cvar::New(/*visual_bullet_trace_local_liveness*/"visual_bullet_trace_local_liveness", cvar.visual_bullet_trace_local_liveness, 0.3);
	Sakura::Cvar::New(/*visual_bullet_trace_local_color[0]*/"visual_bullet_trace_local_color[0]", cvar.visual_bullet_trace_local_color[0]);
	Sakura::Cvar::New(/*visual_bullet_trace_local_color[1]*/"visual_bullet_trace_local_color[1]", cvar.visual_bullet_trace_local_color[1], 1.0);
	Sakura::Cvar::New(/*visual_bullet_trace_local_color[2]*/"visual_bullet_trace_local_color[2]", cvar.visual_bullet_trace_local_color[2]);
	Sakura::Cvar::New(/*visual_bullet_trace_local_color[3]*/"visual_bullet_trace_local_color[3]", cvar.visual_bullet_trace_local_color[3], 1.0);
	Sakura::Cvar::New(/*visual_line_of_sight*/"visual_line_of_sight", cvar.visual_line_of_sight);
	Sakura::Cvar::New(/*visual_line_of_sight_color[0]*/"visual_line_of_sight_color[0]", cvar.visual_line_of_sight_color[0], 1.0);
	Sakura::Cvar::New(/*visual_line_of_sight_color[1]*/"visual_line_of_sight_color[1]", cvar.visual_line_of_sight_color[1], 1.0);
	Sakura::Cvar::New(/*visual_line_of_sight_color[2]*/"visual_line_of_sight_color[2]", cvar.visual_line_of_sight_color[2]);
	Sakura::Cvar::New(/*visual_line_of_sight_color[3]*/"visual_line_of_sight_color[3]", cvar.visual_line_of_sight_color[3], 1.0);
	Sakura::Cvar::New(/*visual_line_of_sight_distance*/"visual_line_of_sight_distance", cvar.visual_line_of_sight_distance, 20.0);
	Sakura::Cvar::New(/*visual_menu_color[0]*/"visual_menu_color[0]", cvar.visual_menu_color[0], Sakura::Theme::Accent.x);
	Sakura::Cvar::New(/*visual_menu_color[1]*/"visual_menu_color[1]", cvar.visual_menu_color[1], Sakura::Theme::Accent.y);
	Sakura::Cvar::New(/*visual_menu_color[2]*/"visual_menu_color[2]", cvar.visual_menu_color[2], Sakura::Theme::Accent.z);
	Sakura::Cvar::New(/*visual_menu_color[3]*/"visual_menu_color[3]", cvar.visual_menu_color[3], Sakura::Theme::Accent.w);
	Sakura::Cvar::New(/*visual_menu_color_header[0]*/"visual_menu_color_header[0]", cvar.visual_menu_color_header[0], Sakura::Theme::MenuHeader.x);
	Sakura::Cvar::New(/*visual_menu_color_header[1]*/"visual_menu_color_header[1]", cvar.visual_menu_color_header[1], Sakura::Theme::MenuHeader.y);
	Sakura::Cvar::New(/*visual_menu_color_header[2]*/"visual_menu_color_header[2]", cvar.visual_menu_color_header[2], Sakura::Theme::MenuHeader.z);
	Sakura::Cvar::New(/*visual_menu_color_header[3]*/"visual_menu_color_header[3]", cvar.visual_menu_color_header[3], Sakura::Theme::MenuHeader.w);
	Sakura::Cvar::New(/*visual_menu_color_items[0]*/"visual_menu_color_items[0]", cvar.visual_menu_color_items[0], Sakura::Theme::MenuItems.x);
	Sakura::Cvar::New(/*visual_menu_color_items[1]*/"visual_menu_color_items[1]", cvar.visual_menu_color_items[1], Sakura::Theme::MenuItems.y);
	Sakura::Cvar::New(/*visual_menu_color_items[2]*/"visual_menu_color_items[2]", cvar.visual_menu_color_items[2], Sakura::Theme::MenuItems.z);
	Sakura::Cvar::New(/*visual_menu_color_items[3]*/"visual_menu_color_items[3]", cvar.visual_menu_color_items[3], Sakura::Theme::MenuItems.w);
	Sakura::Cvar::New(/*visual_menu_color_footer[0]*/"visual_menu_color_footer[0]", cvar.visual_menu_color_footer[0], Sakura::Theme::MenuFooter.x);
	Sakura::Cvar::New(/*visual_menu_color_footer[1]*/"visual_menu_color_footer[1]", cvar.visual_menu_color_footer[1], Sakura::Theme::MenuFooter.y);
	Sakura::Cvar::New(/*visual_menu_color_footer[2]*/"visual_menu_color_footer[2]", cvar.visual_menu_color_footer[2], Sakura::Theme::MenuFooter.z);
	Sakura::Cvar::New(/*visual_menu_color_footer[3]*/"visual_menu_color_footer[3]", cvar.visual_menu_color_footer[3], Sakura::Theme::MenuFooter.w);
	Sakura::Cvar::New(/*visual_menu_color_widgets[0]*/"visual_menu_color_widgets[0]", cvar.visual_menu_color_widgets[0], Sakura::Theme::MenuWidgets.x);
	Sakura::Cvar::New(/*visual_menu_color_widgets[1]*/"visual_menu_color_widgets[1]", cvar.visual_menu_color_widgets[1], Sakura::Theme::MenuWidgets.y);
	Sakura::Cvar::New(/*visual_menu_color_widgets[2]*/"visual_menu_color_widgets[2]", cvar.visual_menu_color_widgets[2], Sakura::Theme::MenuWidgets.z);
	Sakura::Cvar::New(/*visual_menu_color_widgets[3]*/"visual_menu_color_widgets[3]", cvar.visual_menu_color_widgets[3], Sakura::Theme::MenuWidgets.w);
	Sakura::Cvar::New(/*visual_menu_color_tab_selected[0]*/"visual_menu_color_tab_selected[0]", cvar.visual_menu_color_tab_selected[0], Sakura::Theme::MenuTabSelected.x);
	Sakura::Cvar::New(/*visual_menu_color_tab_selected[1]*/"visual_menu_color_tab_selected[1]", cvar.visual_menu_color_tab_selected[1], Sakura::Theme::MenuTabSelected.y);
	Sakura::Cvar::New(/*visual_menu_color_tab_selected[2]*/"visual_menu_color_tab_selected[2]", cvar.visual_menu_color_tab_selected[2], Sakura::Theme::MenuTabSelected.z);
	Sakura::Cvar::New(/*visual_menu_color_tab_selected[3]*/"visual_menu_color_tab_selected[3]", cvar.visual_menu_color_tab_selected[3], Sakura::Theme::MenuTabSelected.w);
	Sakura::Cvar::New(/*visual_menu_color_subtab_selected[0]*/"visual_menu_color_subtab_selected[0]", cvar.visual_menu_color_subtab_selected[0], Sakura::Theme::MenuSubtabSelected.x);
	Sakura::Cvar::New(/*visual_menu_color_subtab_selected[1]*/"visual_menu_color_subtab_selected[1]", cvar.visual_menu_color_subtab_selected[1], Sakura::Theme::MenuSubtabSelected.y);
	Sakura::Cvar::New(/*visual_menu_color_subtab_selected[2]*/"visual_menu_color_subtab_selected[2]", cvar.visual_menu_color_subtab_selected[2], Sakura::Theme::MenuSubtabSelected.z);
	Sakura::Cvar::New(/*visual_menu_color_subtab_selected[3]*/"visual_menu_color_subtab_selected[3]", cvar.visual_menu_color_subtab_selected[3], Sakura::Theme::MenuSubtabSelected.w);
	Sakura::Cvar::New(/*visual_menu_color_logo[0]*/"visual_menu_color_logo[0]", cvar.visual_menu_color_logo[0], Sakura::Theme::Accent.x);
	Sakura::Cvar::New(/*visual_menu_color_logo[1]*/"visual_menu_color_logo[1]", cvar.visual_menu_color_logo[1], Sakura::Theme::Accent.y);
	Sakura::Cvar::New(/*visual_menu_color_logo[2]*/"visual_menu_color_logo[2]", cvar.visual_menu_color_logo[2], Sakura::Theme::Accent.z);
	Sakura::Cvar::New(/*visual_menu_color_logo[3]*/"visual_menu_color_logo[3]", cvar.visual_menu_color_logo[3], Sakura::Theme::Accent.w);
	Sakura::Cvar::New(/*visual_menu_color_footer_text[0]*/"visual_menu_color_footer_text[0]", cvar.visual_menu_color_footer_text[0], Sakura::Theme::TextDim.x);
	Sakura::Cvar::New(/*visual_menu_color_footer_text[1]*/"visual_menu_color_footer_text[1]", cvar.visual_menu_color_footer_text[1], Sakura::Theme::TextDim.y);
	Sakura::Cvar::New(/*visual_menu_color_footer_text[2]*/"visual_menu_color_footer_text[2]", cvar.visual_menu_color_footer_text[2], Sakura::Theme::TextDim.z);
	Sakura::Cvar::New(/*visual_menu_color_footer_text[3]*/"visual_menu_color_footer_text[3]", cvar.visual_menu_color_footer_text[3], Sakura::Theme::TextDim.w);
	Sakura::Cvar::New(/*visual_menu_raining*/"visual_menu_raining", cvar.visual_menu_raining);
	Sakura::Cvar::New(/*visual_menu_raining_count*/"visual_menu_raining_count", cvar.visual_menu_raining_count, 100.0);
	Sakura::Cvar::New(/*visual_menu_raining_type*/"visual_menu_raining_type", cvar.visual_menu_raining_type);
	Sakura::Cvar::New(/*visual_menu_raining_speed_multipler*/"visual_menu_raining_speed_multipler", cvar.visual_menu_raining_speed_multipler, 1.0);
	Sakura::Cvar::New(/*visual_menu_bg_opacity*/"visual_menu_bg_opacity", cvar.visual_menu_bg_opacity, 0.1);
	Sakura::Cvar::New(/*visual_menu_combo_bg_color[0]*/"visual_menu_combo_bg_color[0]", cvar.visual_menu_combo_bg_color[0], 0.125);
	Sakura::Cvar::New(/*visual_menu_combo_bg_color[1]*/"visual_menu_combo_bg_color[1]", cvar.visual_menu_combo_bg_color[1], 0.098);
	Sakura::Cvar::New(/*visual_menu_combo_bg_color[2]*/"visual_menu_combo_bg_color[2]", cvar.visual_menu_combo_bg_color[2], 0.149);
	Sakura::Cvar::New(/*visual_menu_combo_bg_color[3]*/"visual_menu_combo_bg_color[3]", cvar.visual_menu_combo_bg_color[3], 1.0);
	Sakura::Cvar::New(/*visual_menu_slider_bg_color[0]*/"visual_menu_slider_bg_color[0]", cvar.visual_menu_slider_bg_color[0], 0.290);
	Sakura::Cvar::New(/*visual_menu_slider_bg_color[1]*/"visual_menu_slider_bg_color[1]", cvar.visual_menu_slider_bg_color[1], 0.239);
	Sakura::Cvar::New(/*visual_menu_slider_bg_color[2]*/"visual_menu_slider_bg_color[2]", cvar.visual_menu_slider_bg_color[2], 0.322);
	Sakura::Cvar::New(/*visual_menu_slider_bg_color[3]*/"visual_menu_slider_bg_color[3]", cvar.visual_menu_slider_bg_color[3], 1.0);
	Sakura::Cvar::New(/*visual_fog*/"visual_fog", cvar.visual_fog);
	Sakura::Cvar::New(/*visual_fog_density*/"visual_fog_density", cvar.visual_fog_density, 5.0);
	Sakura::Cvar::New(/*visual_fog_color[0]*/"visual_fog_color[0]", cvar.visual_fog_color[0], 1.0);
	Sakura::Cvar::New(/*visual_fog_color[1]*/"visual_fog_color[1]", cvar.visual_fog_color[1], 1.0);
	Sakura::Cvar::New(/*visual_fog_color[2]*/"visual_fog_color[2]", cvar.visual_fog_color[2], 1.0);
	Sakura::Cvar::New(/*visual_fog_color[3]*/"visual_fog_color[3]", cvar.visual_fog_color[3], 1.0);
	Sakura::Cvar::New(/*visual_nosmoke*/"visual_nosmoke", cvar.visual_nosmoke);
	Sakura::Cvar::New(/*visual_box_world_color[0]*/"visual_box_world_color[0]", cvar.visual_box_world_color[0], 1.0);
	Sakura::Cvar::New(/*visual_box_world_color[1]*/"visual_box_world_color[1]", cvar.visual_box_world_color[1], 1.0);
	Sakura::Cvar::New(/*visual_box_world_color[2]*/"visual_box_world_color[2]", cvar.visual_box_world_color[2], 1.0);
	Sakura::Cvar::New(/*visual_box_world_color[3]*/"visual_box_world_color[3]", cvar.visual_box_world_color[3], 1.0);
	Sakura::Cvar::New(/*visual_box_world_type*/"visual_box_world_type", cvar.visual_box_world_type);
	Sakura::Cvar::New(/*visual_box_world_fill*/"visual_box_world_fill", cvar.visual_box_world_fill);
	Sakura::Cvar::New(/*visual_player_glow*/"visual_player_glow", cvar.visual_player_glow);
	Sakura::Cvar::New(/*visual_player_glow_thickness*/"visual_player_glow_thickness", cvar.visual_player_glow_thickness, 12.0);
	Sakura::Cvar::New(/*visual_player_glow_color_ct[0]*/"visual_player_glow_color_ct[0]", cvar.visual_player_glow_color_ct[0]);
	Sakura::Cvar::New(/*visual_player_glow_color_ct[1]*/"visual_player_glow_color_ct[1]", cvar.visual_player_glow_color_ct[1]);
	Sakura::Cvar::New(/*visual_player_glow_color_ct[2]*/"visual_player_glow_color_ct[2]", cvar.visual_player_glow_color_ct[2], 1.0);
	Sakura::Cvar::New(/*visual_player_glow_color_ct[3]*/"visual_player_glow_color_ct[3]", cvar.visual_player_glow_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_player_glow_color_tt[0]*/"visual_player_glow_color_tt[0]", cvar.visual_player_glow_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_player_glow_color_tt[1]*/"visual_player_glow_color_tt[1]", cvar.visual_player_glow_color_tt[1]);
	Sakura::Cvar::New(/*visual_player_glow_color_tt[2]*/"visual_player_glow_color_tt[2]", cvar.visual_player_glow_color_tt[2]);
	Sakura::Cvar::New(/*visual_player_glow_color_tt[3]*/"visual_player_glow_color_tt[3]", cvar.visual_player_glow_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_viewmodel_glow*/"visual_viewmodel_glow", cvar.visual_viewmodel_glow);
	Sakura::Cvar::New(/*visual_viewmodel_glow_thickness*/"visual_viewmodel_glow_thickness", cvar.visual_viewmodel_glow_thickness, 1.0);
	Sakura::Cvar::New(/*visual_viewmodel_glow_color[0]*/"visual_viewmodel_glow_color[0]", cvar.visual_viewmodel_glow_color[0], 1.0);
	Sakura::Cvar::New(/*visual_viewmodel_glow_color[1]*/"visual_viewmodel_glow_color[1]", cvar.visual_viewmodel_glow_color[1], 1.0);
	Sakura::Cvar::New(/*visual_viewmodel_glow_color[2]*/"visual_viewmodel_glow_color[2]", cvar.visual_viewmodel_glow_color[2], 1.0);
	Sakura::Cvar::New(/*visual_viewmodel_glow_color[3]*/"visual_viewmodel_glow_color[3]", cvar.visual_viewmodel_glow_color[3], 1.0);
	Sakura::Cvar::New(/*visual_dont_render_players*/"visual_dont_render_players", cvar.visual_dont_render_players);
	Sakura::Cvar::New(/*visual_remove_scope*/"visual_remove_scope", cvar.visual_remove_scope);
	Sakura::Cvar::New(/*visual_fakelag_history_local*/"visual_fakelag_history_local", cvar.visual_fakelag_history_local);
	Sakura::Cvar::New(/*visual_fakelag_history_local_light*/"visual_fakelag_history_local_light", cvar.visual_fakelag_history_local_light);
	Sakura::Cvar::New(/*visual_fakelag_history_local_chams*/"visual_fakelag_history_local_chams", cvar.visual_fakelag_history_local_chams);
	Sakura::Cvar::New(/*visual_fakelag_history_local_wireframe*/"visual_fakelag_history_local_wireframe", cvar.visual_fakelag_history_local_wireframe);
	Sakura::Cvar::New(/*visual_fakelag_history_local_wireframe_mode*/"visual_fakelag_history_local_wireframe_mode", cvar.visual_fakelag_history_local_wireframe_mode);
	Sakura::Cvar::New(/*visual_fakelag_history_local_light_color[0]*/"visual_fakelag_history_local_light_color[0]", cvar.visual_fakelag_history_local_light_color[0]);
	Sakura::Cvar::New(/*visual_fakelag_history_local_light_color[1]*/"visual_fakelag_history_local_light_color[1]", cvar.visual_fakelag_history_local_light_color[1], 1.0);
	Sakura::Cvar::New(/*visual_fakelag_history_local_light_color[2]*/"visual_fakelag_history_local_light_color[2]", cvar.visual_fakelag_history_local_light_color[2]);
	Sakura::Cvar::New(/*visual_fakelag_history_local_light_color[3]*/"visual_fakelag_history_local_light_color[3]", cvar.visual_fakelag_history_local_light_color[3], 1.0);
	Sakura::Cvar::New(/*visual_fakelag_history_local_chams_color[0]*/"visual_fakelag_history_local_chams_color[0]", cvar.visual_fakelag_history_local_chams_color[0]);
	Sakura::Cvar::New(/*visual_fakelag_history_local_chams_color[1]*/"visual_fakelag_history_local_chams_color[1]", cvar.visual_fakelag_history_local_chams_color[1], 1.0);
	Sakura::Cvar::New(/*visual_fakelag_history_local_chams_color[2]*/"visual_fakelag_history_local_chams_color[2]", cvar.visual_fakelag_history_local_chams_color[2]);
	Sakura::Cvar::New(/*visual_fakelag_history_local_chams_color[3]*/"visual_fakelag_history_local_chams_color[3]", cvar.visual_fakelag_history_local_chams_color[3], 1.0);
	Sakura::Cvar::New(/*visual_deathmark_enable*/"visual_deathmark_enable", cvar.visual_deathmark_enable);
	Sakura::Cvar::New(/*visual_deathmark_seconds*/"visual_deathmark_seconds", cvar.visual_deathmark_seconds, 5.0);
	Sakura::Cvar::New(/*visual_deathmark_glow*/"visual_deathmark_glow", cvar.visual_deathmark_glow);
	Sakura::Cvar::New(/*visual_deathmark_transparency*/"visual_deathmark_transparency", cvar.visual_deathmark_transparency, 128.0);
	Sakura::Cvar::New(/*visual_deathmark_color[0]*/"visual_deathmark_color[0]", cvar.visual_deathmark_color[0], 1.0);
	Sakura::Cvar::New(/*visual_deathmark_color[1]*/"visual_deathmark_color[1]", cvar.visual_deathmark_color[1], 1.0);
	Sakura::Cvar::New(/*visual_deathmark_color[2]*/"visual_deathmark_color[2]", cvar.visual_deathmark_color[2], 1.0);
	Sakura::Cvar::New(/*visual_deathmark_color[3]*/"visual_deathmark_color[3]", cvar.visual_deathmark_color[3], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight*/"visual_player_dynamiclight", cvar.visual_player_dynamiclight);
	Sakura::Cvar::New(/*visual_player_dynamiclight_radius*/"visual_player_dynamiclight_radius", cvar.visual_player_dynamiclight_radius, 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_fading*/"visual_player_dynamiclight_fading", cvar.visual_player_dynamiclight_fading);
	Sakura::Cvar::New(/*visual_player_dynamiclight_fading_speed*/"visual_player_dynamiclight_fading_speed", cvar.visual_player_dynamiclight_fading_speed, 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_tt[0]*/"visual_player_dynamiclight_color_tt[0]", cvar.visual_player_dynamiclight_color_tt[0], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_tt[1]*/"visual_player_dynamiclight_color_tt[1]", cvar.visual_player_dynamiclight_color_tt[1], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_tt[2]*/"visual_player_dynamiclight_color_tt[2]", cvar.visual_player_dynamiclight_color_tt[2]);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_tt[3]*/"visual_player_dynamiclight_color_tt[3]", cvar.visual_player_dynamiclight_color_tt[3], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_ct[0]*/"visual_player_dynamiclight_color_ct[0]", cvar.visual_player_dynamiclight_color_ct[0]);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_ct[1]*/"visual_player_dynamiclight_color_ct[1]", cvar.visual_player_dynamiclight_color_ct[1], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_ct[2]*/"visual_player_dynamiclight_color_ct[2]", cvar.visual_player_dynamiclight_color_ct[2], 1.0);
	Sakura::Cvar::New(/*visual_player_dynamiclight_color_ct[3]*/"visual_player_dynamiclight_color_ct[3]", cvar.visual_player_dynamiclight_color_ct[3], 1.0);
	Sakura::Cvar::New(/*visual_hud*/"visual_hud", cvar.visual_hud);
	Sakura::Cvar::New(/*visual_hud_color[0]*/"visual_hud_color[0]", cvar.visual_hud_color[0]);
	Sakura::Cvar::New(/*visual_hud_color[1]*/"visual_hud_color[1]", cvar.visual_hud_color[1], 1.0);
	Sakura::Cvar::New(/*visual_hud_color[2]*/"visual_hud_color[2]", cvar.visual_hud_color[2]);

	Sakura::Cvar::New(/*visual_fakelag_history_local_wireframe_line_width*/"visual_fakelag_history_local_wireframe_line_width", cvar.visual_fakelag_history_local_wireframe_line_width, 1.0);
	Sakura::Cvar::New(/*visual_fakelag_history_local_wireframe_point_size*/"visual_fakelag_history_local_wireframe_point_size", cvar.visual_fakelag_history_local_wireframe_point_size, 1.0);
	Sakura::Cvar::New(/*chams_view_model_wireframe_line_width*/"chams_view_model_wireframe_line_width", cvar.chams_view_model_wireframe_line_width, 1.0);
	Sakura::Cvar::New(/*chams_view_model_wireframe_point_size*/"chams_view_model_wireframe_point_size", cvar.chams_view_model_wireframe_point_size, 1.0);
	Sakura::Cvar::New(/*chams_player_wireframe_line_width*/"chams_player_wireframe_line_width", cvar.chams_player_wireframe_line_width, 1.0);
	Sakura::Cvar::New(/*chams_player_wireframe_point_size*/"chams_player_wireframe_point_size", cvar.chams_player_wireframe_point_size, 1.0);
	Sakura::Cvar::New(/*chams_world_wireframe_line_width*/"chams_world_wireframe_line_width", cvar.chams_world_wireframe_line_width, 1.0);
	Sakura::Cvar::New(/*chams_world_wireframe_point_size*/"chams_world_wireframe_point_size", cvar.chams_world_wireframe_point_size, 1.0);
	Sakura::Cvar::New(/*chams_local_wireframe_line_width*/"chams_local_wireframe_line_width", cvar.chams_local_wireframe_line_width, 1.0);
	Sakura::Cvar::New(/*chams_local_wireframe_point_size*/"chams_local_wireframe_point_size", cvar.chams_local_wireframe_point_size, 1.0);

	Sakura::Cvar::New(/*skeleton_player_bone*/"skeleton_player_bone", cvar.skeleton_player_bone);
	Sakura::Cvar::New(/*skeleton_player_bone_color_tt[0]*/"skeleton_player_bone_color_tt[0]", cvar.skeleton_player_bone_color_tt[0], 1.0);
	Sakura::Cvar::New(/*skeleton_player_bone_color_tt[1]*/"skeleton_player_bone_color_tt[1]", cvar.skeleton_player_bone_color_tt[1]);
	Sakura::Cvar::New(/*skeleton_player_bone_color_tt[2]*/"skeleton_player_bone_color_tt[2]", cvar.skeleton_player_bone_color_tt[2]);
	Sakura::Cvar::New(/*skeleton_player_bone_color_tt[3]*/"skeleton_player_bone_color_tt[3]", cvar.skeleton_player_bone_color_tt[3], 1.0);
	Sakura::Cvar::New(/*skeleton_player_bone_color_ct[0]*/"skeleton_player_bone_color_ct[0]", cvar.skeleton_player_bone_color_ct[0]);
	Sakura::Cvar::New(/*skeleton_player_bone_color_ct[1]*/"skeleton_player_bone_color_ct[1]", cvar.skeleton_player_bone_color_ct[1]);
	Sakura::Cvar::New(/*skeleton_player_bone_color_ct[2]*/"skeleton_player_bone_color_ct[2]", cvar.skeleton_player_bone_color_ct[2], 1.0);
	Sakura::Cvar::New(/*skeleton_player_bone_color_ct[3]*/"skeleton_player_bone_color_ct[3]", cvar.skeleton_player_bone_color_ct[3], 1.0);
	Sakura::Cvar::New(/*skeleton_player_hitbox*/"skeleton_player_hitbox", cvar.skeleton_player_hitbox);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_tt[0]*/"skeleton_player_hitbox_color_tt[0]", cvar.skeleton_player_hitbox_color_tt[0], 1.0);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_tt[1]*/"skeleton_player_hitbox_color_tt[1]", cvar.skeleton_player_hitbox_color_tt[1]);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_tt[2]*/"skeleton_player_hitbox_color_tt[2]", cvar.skeleton_player_hitbox_color_tt[2]);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_tt[3]*/"skeleton_player_hitbox_color_tt[3]", cvar.skeleton_player_hitbox_color_tt[3], 1.0);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_ct[0]*/"skeleton_player_hitbox_color_ct[0]", cvar.skeleton_player_hitbox_color_ct[0]);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_ct[1]*/"skeleton_player_hitbox_color_ct[1]", cvar.skeleton_player_hitbox_color_ct[1]);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_ct[2]*/"skeleton_player_hitbox_color_ct[2]", cvar.skeleton_player_hitbox_color_ct[2], 1.0);
	Sakura::Cvar::New(/*skeleton_player_hitbox_color_ct[3]*/"skeleton_player_hitbox_color_ct[3]", cvar.skeleton_player_hitbox_color_ct[3], 1.0);
	Sakura::Cvar::New(/*skeleton_view_model_hitbox*/"skeleton_view_model_hitbox", cvar.skeleton_view_model_hitbox);
	Sakura::Cvar::New(/*skeleton_view_model_hitbox_color[0]*/"skeleton_view_model_hitbox_color[0]", cvar.skeleton_view_model_hitbox_color[0]);
	Sakura::Cvar::New(/*skeleton_view_model_hitbox_color[1]*/"skeleton_view_model_hitbox_color[1]", cvar.skeleton_view_model_hitbox_color[1], 1.0);
	Sakura::Cvar::New(/*skeleton_view_model_hitbox_color[2]*/"skeleton_view_model_hitbox_color[2]", cvar.skeleton_view_model_hitbox_color[2]);
	Sakura::Cvar::New(/*skeleton_view_model_hitbox_color[3]*/"skeleton_view_model_hitbox_color[3]", cvar.skeleton_view_model_hitbox_color[3], 1.0);
	Sakura::Cvar::New(/*skeleton_world_bone*/"skeleton_world_bone", cvar.skeleton_world_bone);
	Sakura::Cvar::New(/*skeleton_world_bone_color[0]*/"skeleton_world_bone_color[0]", cvar.skeleton_world_bone_color[0], 1.0);
	Sakura::Cvar::New(/*skeleton_world_bone_color[1]*/"skeleton_world_bone_color[1]", cvar.skeleton_world_bone_color[1], 1.0);
	Sakura::Cvar::New(/*skeleton_world_bone_color[2]*/"skeleton_world_bone_color[2]", cvar.skeleton_world_bone_color[2], 1.0);
	Sakura::Cvar::New(/*skeleton_world_bone_color[3]*/"skeleton_world_bone_color[3]", cvar.skeleton_world_bone_color[3], 1.0);
	Sakura::Cvar::New(/*skeleton_world_hitbox*/"skeleton_world_hitbox", cvar.skeleton_world_hitbox);
	Sakura::Cvar::New(/*skeleton_world_hitbox_color[0]*/"skeleton_world_hitbox_color[0]", cvar.skeleton_world_hitbox_color[0], 1.0);
	Sakura::Cvar::New(/*skeleton_world_hitbox_color[1]*/"skeleton_world_hitbox_color[1]", cvar.skeleton_world_hitbox_color[1], 1.0);
	Sakura::Cvar::New(/*skeleton_world_hitbox_color[2]*/"skeleton_world_hitbox_color[2]", cvar.skeleton_world_hitbox_color[2], 1.0);
	Sakura::Cvar::New(/*skeleton_world_hitbox_color[3]*/"skeleton_world_hitbox_color[3]", cvar.skeleton_world_hitbox_color[3], 1.0);
	
	Sakura::Cvar::New(/*gui_key*/"gui_key", cvar.gui_key, -1.0);
	Sakura::Cvar::New(/*radio_kill_sound*/"radio_kill_sound", cvar.radio_kill_sound);
	Sakura::Cvar::New(/*radio_kill_volume*/"radio_kill_volume", cvar.radio_kill_volume, 15.0);
	Sakura::Cvar::New(/*afk_anti*/"afk_anti", cvar.afk_anti);
	Sakura::Cvar::New(/*afk_time*/"afk_time", cvar.afk_time, 90.0);
	Sakura::Cvar::New(/*afk_yaw*/"afk_yaw", cvar.afk_yaw, 5.0);
	Sakura::Cvar::New(/*steamid*/"steamid", cvar.steamid);
	Sakura::Cvar::New(/*id1*/"id1", cvar.id1, 1.0);
	Sakura::Cvar::New(/*id2*/"id2", cvar.id2, 2.0);
	Sakura::Cvar::New(/*id3*/"id3", cvar.id3, 3.0);
	Sakura::Cvar::New(/*id4*/"id4", cvar.id4, 4.0);
	Sakura::Cvar::New(/*id5*/"id5", cvar.id5, 5.0);
	Sakura::Cvar::New(/*id6*/"id6", cvar.id6, 6.0);
	Sakura::Cvar::New(/*id7*/"id7", cvar.id7, 7.0);
	
	Sakura::Cvar::New(/*radar*/"radar", cvar.radar);
	Sakura::Cvar::New(/*radar_zoom*/"radar_zoom", cvar.radar_zoom, 5.0);
	Sakura::Cvar::New(/*radar_point_size*/"radar_point_size", cvar.radar_point_size, 5.0);

	Sakura::Cvar::New(/*visual_local_glow*/"visual_local_glow", cvar.visual_local_glow);
	Sakura::Cvar::New(/*visual_local_glow_thickness*/"visual_local_glow_thickness", cvar.visual_local_glow_thickness, 12.0);
	Sakura::Cvar::New(/*visual_local_glow_color[0]*/"visual_local_glow_color[0]", cvar.visual_local_glow_color[0], 1.0);
	Sakura::Cvar::New(/*visual_local_glow_color[1]*/"visual_local_glow_color[1]", cvar.visual_local_glow_color[1], 1.0);
	Sakura::Cvar::New(/*visual_local_glow_color[2]*/"visual_local_glow_color[2]", cvar.visual_local_glow_color[2], 1.0);
	Sakura::Cvar::New(/*visual_local_glow_color[3]*/"visual_local_glow_color[3]", cvar.visual_local_glow_color[3], 1.0);
	
	Sakura::Cvar::New(/*chams_local*/"chams_local", cvar.chams_local);
	Sakura::Cvar::New(/*chams_local_wireframe*/"chams_local_wireframe", cvar.chams_local_wireframe);
	Sakura::Cvar::New(/*chams_local_wireframe_mode*/"chams_local_wireframe_mode", cvar.chams_local_wireframe_mode);
	Sakura::Cvar::New(/*chams_local_color[0]*/"chams_local_color[0]", cvar.chams_local_color[0], 1.0);
	Sakura::Cvar::New(/*chams_local_color[1]*/"chams_local_color[1]", cvar.chams_local_color[1], 1.0);
	Sakura::Cvar::New(/*chams_local_color[2]*/"chams_local_color[2]", cvar.chams_local_color[2], 1.0);
	Sakura::Cvar::New(/*chams_local_color[3]*/"chams_local_color[3]", cvar.chams_local_color[3], 1.0);
	Sakura::Cvar::New(/*chams_view_model*/"chams_view_model", cvar.chams_view_model);
	Sakura::Cvar::New(/*chams_view_model_wireframe*/"chams_view_model_wireframe", cvar.chams_view_model_wireframe);
	Sakura::Cvar::New(/*chams_view_model_wireframe_mode*/"chams_view_model_wireframe_mode", cvar.chams_view_model_wireframe_mode);
	Sakura::Cvar::New(/*chams_player*/"chams_player", cvar.chams_player);
	Sakura::Cvar::New(/*chams_player_wireframe*/"chams_player_wireframe", cvar.chams_player_wireframe);
	Sakura::Cvar::New(/*chams_player_wireframe_mode*/"chams_player_wireframe_mode", cvar.chams_player_wireframe_mode);
	Sakura::Cvar::New(/*chams_player_color_tt[0]*/"chams_player_color_tt[0]", cvar.chams_player_color_tt[0], 1.0);
	Sakura::Cvar::New(/*chams_player_color_tt[1]*/"chams_player_color_tt[1]", cvar.chams_player_color_tt[1]);
	Sakura::Cvar::New(/*chams_player_color_tt[2]*/"chams_player_color_tt[2]", cvar.chams_player_color_tt[2]);
	Sakura::Cvar::New(/*chams_player_color_tt[3]*/"chams_player_color_tt[3]", cvar.chams_player_color_tt[3], 1.0);
	Sakura::Cvar::New(/*chams_player_color_ct[0]*/"chams_player_color_ct[0]", cvar.chams_player_color_ct[0]);
	Sakura::Cvar::New(/*chams_player_color_ct[1]*/"chams_player_color_ct[1]", cvar.chams_player_color_ct[1]);
	Sakura::Cvar::New(/*chams_player_color_ct[2]*/"chams_player_color_ct[2]", cvar.chams_player_color_ct[2], 1.0);
	Sakura::Cvar::New(/*chams_player_color_ct[3]*/"chams_player_color_ct[3]", cvar.chams_player_color_ct[3], 1.0);
	Sakura::Cvar::New(/*chams_player_wall*/"chams_player_wall", cvar.chams_player_wall);
	Sakura::Cvar::New(/*chams_player_wall_color_tt[0]*/"chams_player_wall_color_tt[0]", cvar.chams_player_wall_color_tt[0], 1.0);
	Sakura::Cvar::New(/*chams_player_wall_color_tt[1]*/"chams_player_wall_color_tt[1]", cvar.chams_player_wall_color_tt[1]);
	Sakura::Cvar::New(/*chams_player_wall_color_tt[2]*/"chams_player_wall_color_tt[2]", cvar.chams_player_wall_color_tt[2], 1.0);
	Sakura::Cvar::New(/*chams_player_wall_color_tt[3]*/"chams_player_wall_color_tt[3]", cvar.chams_player_wall_color_tt[3], 1.0);
	Sakura::Cvar::New(/*chams_player_wall_color_ct[0]*/"chams_player_wall_color_ct[0]", cvar.chams_player_wall_color_ct[0]);
	Sakura::Cvar::New(/*chams_player_wall_color_ct[1]*/"chams_player_wall_color_ct[1]", cvar.chams_player_wall_color_ct[1], 1.0);
	Sakura::Cvar::New(/*chams_player_wall_color_ct[2]*/"chams_player_wall_color_ct[2]", cvar.chams_player_wall_color_ct[2], 1.0);
	Sakura::Cvar::New(/*chams_player_wall_color_ct[3]*/"chams_player_wall_color_ct[3]", cvar.chams_player_wall_color_ct[3], 1.0);
	Sakura::Cvar::New(/*chams_world*/"chams_world", cvar.chams_world);
	Sakura::Cvar::New(/*chams_world_color[0]*/"chams_world_color[0]", cvar.chams_world_color[0], 1.0);
	Sakura::Cvar::New(/*chams_world_color[1]*/"chams_world_color[1]", cvar.chams_world_color[1], 1.0);
	Sakura::Cvar::New(/*chams_world_color[2]*/"chams_world_color[2]", cvar.chams_world_color[2], 1.0);
	Sakura::Cvar::New(/*chams_world_color[3]*/"chams_world_color[3]", cvar.chams_world_color[3], 1.0);
	Sakura::Cvar::New(/*chams_world_wireframe*/"chams_world_wireframe", cvar.chams_world_wireframe);
	Sakura::Cvar::New(/*chams_world_wireframe_mode*/"chams_world_wireframe_mode", cvar.chams_world_wireframe_mode);
	Sakura::Cvar::New(/*chams_world_wall*/"chams_world_wall", cvar.chams_world_wall);
	Sakura::Cvar::New(/*chams_world_wall_color[0]*/"chams_world_wall_color[0]", cvar.chams_world_wall_color[0], 1.0);
	Sakura::Cvar::New(/*chams_world_wall_color[1]*/"chams_world_wall_color[1]", cvar.chams_world_wall_color[1], 1.0);
	Sakura::Cvar::New(/*chams_world_wall_color[2]*/"chams_world_wall_color[2]", cvar.chams_world_wall_color[2], 1.0);
	Sakura::Cvar::New(/*chams_world_wall_color[3]*/"chams_world_wall_color[3]", cvar.chams_world_wall_color[3], 1.0);
	
	Sakura::Cvar::New(/*rainbow_player_light_tt*/"rainbow_player_light_tt", cvar.rainbow_player_light_tt);
	Sakura::Cvar::New(/*rainbow_player_light_ct*/"rainbow_player_light_ct", cvar.rainbow_player_light_ct);
	Sakura::Cvar::New(/*rainbow_viewmodel*/"rainbow_viewmodel", cvar.rainbow_viewmodel);
	Sakura::Cvar::New(/*rainbow_viewmodel_glow*/"rainbow_viewmodel_glow", cvar.rainbow_viewmodel_glow);
	Sakura::Cvar::New(/*rainbow_viewmodel_light*/"rainbow_viewmodel_light", cvar.rainbow_viewmodel_light);
	Sakura::Cvar::New(/*rainbow_viewmodel_hitbox*/"rainbow_viewmodel_hitbox", cvar.rainbow_viewmodel_hitbox);
	Sakura::Cvar::New(/*rainbow_snaplines_tt*/"rainbow_snaplines_tt", cvar.rainbow_snaplines_tt);
	Sakura::Cvar::New(/*rainbow_snaplines_ct*/"rainbow_snaplines_ct", cvar.rainbow_snaplines_ct);
	Sakura::Cvar::New(/*rainbow_menu*/"rainbow_menu", cvar.rainbow_menu);
	Sakura::Cvar::New(/*rainbow_lambert_local*/"rainbow_lambert_local", cvar.rainbow_lambert_local);
	Sakura::Cvar::New(/*rainbow_chams_local*/"rainbow_chams_local", cvar.rainbow_chams_local);
	Sakura::Cvar::New(/*rainbow_chams_local_fake*/"rainbow_chams_local_fake", cvar.rainbow_chams_local_fake);
	Sakura::Cvar::New(/*rainbow_glow_player_tt*/"rainbow_glow_player_tt", cvar.rainbow_glow_player_tt);
	Sakura::Cvar::New(/*rainbow_glow_player_ct*/"rainbow_glow_player_ct", cvar.rainbow_glow_player_ct);
	Sakura::Cvar::New(/*rainbow_chams_player_ct*/"rainbow_chams_player_ct", cvar.rainbow_chams_player_ct);
	Sakura::Cvar::New(/*rainbow_chams_player_tt*/"rainbow_chams_player_tt", cvar.rainbow_chams_player_tt);
	Sakura::Cvar::New(/*rainbow_chams_world*/"rainbow_chams_world", cvar.rainbow_chams_world);
	Sakura::Cvar::New(/*rainbow_grenade_trajectory_line*/"rainbow_grenade_trajectory_line", cvar.rainbow_grenade_trajectory_line);
	Sakura::Cvar::New(/*rainbow_grenade_trajectory_point*/"rainbow_grenade_trajectory_point", cvar.rainbow_grenade_trajectory_point);
	Sakura::Cvar::New(/*rainbow_route_line*/"rainbow_route_line", cvar.rainbow_route_line);
	Sakura::Cvar::New(/*rainbow_route_point*/"rainbow_route_point", cvar.rainbow_route_point);
	Sakura::Cvar::New(/*rainbow_local_history*/"rainbow_local_history", cvar.rainbow_local_history);
	Sakura::Cvar::New(/*rainbow_backtrack_light*/"rainbow_backtrack_light", cvar.rainbow_backtrack_light);
	Sakura::Cvar::New(/*rainbow_backtrack_chams*/"rainbow_backtrack_chams", cvar.rainbow_backtrack_chams);
	Sakura::Cvar::New(/*rainbow_world_light*/"rainbow_world_light", cvar.rainbow_world_light);
	Sakura::Cvar::New(/*rainbow_deathmark_glow*/"rainbow_deathmark_glow", cvar.rainbow_deathmark_glow);
	Sakura::Cvar::New(/*rainbow_skeleton_tt*/"rainbow_skeleton_tt", cvar.rainbow_skeleton_tt);
	Sakura::Cvar::New(/*rainbow_skeleton_ct*/"rainbow_skeleton_ct", cvar.rainbow_skeleton_ct);
	Sakura::Cvar::New(/*rainbow_box_tt*/"rainbow_box_tt", cvar.rainbow_box_tt);
	Sakura::Cvar::New(/*rainbow_box_ct*/"rainbow_box_ct", cvar.rainbow_box_ct);
	Sakura::Cvar::New(/*rainbow_world_box*/"rainbow_world_box", cvar.rainbow_world_box);
	Sakura::Cvar::New(/*rainbow_world_bone*/"rainbow_world_bone", cvar.rainbow_world_bone);
	Sakura::Cvar::New(/*rainbow_world_hitbox*/"rainbow_world_hitbox", cvar.rainbow_world_hitbox);
	Sakura::Cvar::New(/*rainbow_world_maplight*/"rainbow_world_maplight", cvar.rainbow_world_maplight);
	Sakura::Cvar::New(/*rainbow_local_glow*/"rainbow_local_glow", cvar.rainbow_local_glow);
	Sakura::Cvar::New(/*rainbow_hud*/"rainbow_hud", cvar.rainbow_hud);
}

void SaveCvar()
{
	std::ofstream ofs(Sakura::File::GetSakuraDir(Sakura::Config::GetCurrent().c_str()).c_str());
	Sakura::Config::Save(ofs);
	ofs.close();
}

void LoadCvar()
{
	entries.clear();
	names.clear();
	cvar.init();
	if (Sakura::File::Exists(Sakura::File::GetSakuraDir(Sakura::Config::GetCurrent().c_str()).c_str()))
		Sakura::Config::Load();
}
#include "../../../client.h"

#include <array>
#include <set>
#include <unordered_map>
#include <cctype>

namespace Ui = Sakura::Menu::Ui;

static float AnimApproach(float current, float target, float speed)
{
	const float dt = ImMin(ImGui::GetIO().DeltaTime, 0.05f);
	const float k = 1.0f - expf(-speed * dt);
	float v = current + (target - current) * k;
	if (fabsf(target - v) < 0.0006f)
		v = target;
	return v;
}

static float EaseOutCubic(float t)
{
	t = ImClamp(t, 0.0f, 1.0f);
	float u = 1.0f - t;
	return 1.0f - u * u * u;
}

namespace
{
	struct MenuWeatherParticle
	{
		float x = 0.0f;
		float y = 0.0f;
		float speed = 0.0f;
		float size = 0.0f;
		float drift = 0.0f;
		float phase = 0.0f;
		float opacity = 0.0f;
	};

	struct MenuWeatherState
	{
		int mode = -1;
		int width = 0;
		int height = 0;
		std::array<MenuWeatherParticle, 500> particles{};
	};

	float WeatherRandom01()
	{
		return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
	}

	std::array<MenuWeatherParticle, 500>& GetMenuWeatherState(const int mode, const ImVec2& display)
	{
		static MenuWeatherState state;
		const int width = static_cast<int>(display.x);
		const int height = static_cast<int>(display.y);
		if (state.mode == mode && state.width == width && state.height == height)
			return state.particles;

		state.mode = mode;
		state.width = width;
		state.height = height;
		const float w = ImMax(1.0f, display.x);
		const float h = ImMax(1.0f, display.y);
		for (MenuWeatherParticle& p : state.particles)
		{
			const float r = WeatherRandom01();
			const float r2 = WeatherRandom01();
			p.phase = WeatherRandom01() * 6.2831853f;
			p.x = WeatherRandom01() * w;
			p.y = WeatherRandom01() * h;
			if (mode == 0)
			{
				p.speed = h * (0.04f + r * 0.055f);
				p.size = 1.0f + r2 * 2.3f;
				p.drift = (WeatherRandom01() - 0.5f) * w * 0.035f;
				p.opacity = 0.45f + r2 * 0.45f;
			}
			else
			{
				p.speed = h * (0.62f + r * 0.65f);
				p.size = h * (0.022f + r2 * 0.032f);
				p.drift = w * (0.12f + r * 0.10f);
				p.opacity = 0.14f + r2 * 0.26f;
			}
		}
		return state.particles;
	}

	void DrawMenuWeather(ImDrawList* dl, const ImVec2& origin, const float menu_alpha)
	{
		if (!dl || !cvar.visual_menu_raining)
			return;
		const ImVec2 display = ImGui::GetIO().DisplaySize;
		if (display.x < 2.0f || display.y < 2.0f)
			return;

		const int mode = static_cast<int>(cvar.visual_menu_raining_type) == 1 ? 1 : 0;
		const int count = ImClamp(static_cast<int>(cvar.visual_menu_raining_count), 0, 500);
		if (count <= 0)
			return;

		auto& particles = GetMenuWeatherState(mode, display);
		const float dt = ImMin(ImGui::GetIO().DeltaTime, 0.05f) * ImMax(0.0f, cvar.visual_menu_raining_speed_multipler);
		const float time = static_cast<float>(ImGui::GetTime());
		const float fade = ImClamp(menu_alpha, 0.0f, 1.0f);

		if (mode == 0)
		{
			const float snow_alpha = 0.93f * fade;
			for (int i = 0; i < count; ++i)
			{
				MenuWeatherParticle& p = particles[i];
				p.y += p.speed * dt;
				p.x += (p.drift + sinf(time * 0.72f + p.phase) * 10.0f) * dt;
				if (p.y > display.y + p.size + 2.0f)
				{
					p.y = -p.size - 2.0f;
					p.x = WeatherRandom01() * display.x;
				}
				if (p.x < -p.size - 4.0f)
					p.x = display.x + p.size + 4.0f;
				else if (p.x > display.x + p.size + 4.0f)
					p.x = -p.size - 4.0f;

				const ImVec2 pos(origin.x + p.x, origin.y + p.y);
				const float twinkle = 0.78f + 0.22f * sinf(time * 1.15f + p.phase);
				const float a = p.opacity * twinkle * snow_alpha;
				dl->AddCircleFilled(pos, p.size * 2.15f, ImColor(0.86f, 0.90f, 1.0f, a * 0.22f), 12);
				dl->AddCircleFilled(pos, p.size, ImColor(0.95f, 0.96f, 1.0f, a), 12);
			}
		}
		else
		{
			const float rain_alpha = 0.88f * fade;
			for (int i = 0; i < count; ++i)
			{
				MenuWeatherParticle& p = particles[i];
				p.y += p.speed * dt;
				p.x += p.drift * dt;
				if (p.y > display.y + p.size + 8.0f)
				{
					p.y = -p.size - WeatherRandom01() * display.y * 0.15f;
					p.x = WeatherRandom01() * (display.x + 80.0f) - 40.0f;
				}
				if (p.x > display.x + 40.0f)
					p.x = -40.0f;
				else if (p.x < -40.0f)
					p.x = display.x + 40.0f;

				const float invSpeed = p.speed > 0.001f ? 1.0f / p.speed : 0.0f;
				const ImVec2 end(origin.x + p.x, origin.y + p.y);
				const ImVec2 start(end.x - p.drift * invSpeed * p.size, end.y - p.size);
				dl->AddLine(start, end, ImColor(0.78f, 0.84f, 0.96f, p.opacity * rain_alpha), 1.0f);
			}
		}
	}
}

int Sakura::Menu::currentAlphaFade;
int Sakura::Menu::itemWidth = 245;
int tab = 0;
int ragebottab = 0, legitbottab = 0, visualstab = 0, misctab = 0, sakuratab = 0, luatab = 0, servertab = 0;

bool bShowMenu = false;
bool keysmenu[256];
bool changeWindowFocus = true;

ImFont* Sakura::Menu::Fonts::defaultFont = nullptr;
ImFont* Sakura::Menu::Fonts::icons = nullptr;
ImFont* Sakura::Menu::Fonts::titleTabFont = nullptr;
ImFont* Sakura::Menu::Fonts::titleCheatFont = nullptr;
ImFont* Sakura::Menu::Fonts::weaponsFont = nullptr;

static int g_visual_sub = 0;
static char g_search[128] = {};
static std::set<std::string> g_open_keys;
static std::unordered_map<std::string, float> g_open_anim;

static float GroupOpenAnim(const std::string& key, const bool open)
{
	float& value = g_open_anim[key];
	value = AnimApproach(value, open ? 1.0f : 0.0f, 16.0f);
	return value;
}

static ImU32 UiColor(const float* rgb, const float alpha)
{
	return ImGui::GetColorU32(ImVec4(rgb[0], rgb[1], rgb[2], alpha));
}

static ImVec4 UiColorVec(const float* rgb, const float alpha)
{
	return ImVec4(rgb[0], rgb[1], rgb[2], alpha);
}

ImColor Sakura::Menu::GetMenuColor(float alpha)
{
	if (cvar.rainbow_menu)
		return ImColor(color_blue, color_green, color_red, alpha);

	return ImColor(cvar.visual_menu_color[0], cvar.visual_menu_color[1], cvar.visual_menu_color[2], alpha);
}

char* KeyEventChar(int Key)
{
	switch (Key)
	{
	case K_TAB: return "Tab";
	case K_ENTER: return "Enter";
	case K_ESCAPE: return "Escape";
	case K_SPACE: return "Space";
	case K_0: return "0";
	case K_1: return "1";
	case K_2: return "2";
	case K_3: return "3";
	case K_4: return "4";
	case K_5: return "5";
	case K_6: return "6";
	case K_7: return "7";
	case K_8: return "8";
	case K_9: return "9";
	case K_A: return "A";
	case K_B: return "B";
	case K_C: return "C";
	case K_D: return "D";
	case K_E: return "E";
	case K_F: return "F";
	case K_G: return "G";
	case K_H: return "H";
	case K_I: return "I";
	case K_J: return "J";
	case K_K: return "K";
	case K_L: return "L";
	case K_M: return "M";
	case K_N: return "N";
	case K_O: return "O";
	case K_P: return "P";
	case K_Q: return "Q";
	case K_R: return "R";
	case K_S: return "S";
	case K_T: return "T";
	case K_U: return "U";
	case K_V: return "V";
	case K_W: return "W";
	case K_X: return "X";
	case K_Y: return "Y";
	case K_Z: return "Z";
	case K_BACKSPACE: return "Backspace";
	case K_UPARROW: return "Up Arrow";
	case K_DOWNARROW: return "Down Arrow";
	case K_LEFTARROW: return "Left Arrow";
	case K_RIGHTARROW: return "Right Arrow";
	case K_ALT: return "Alt";
	case K_CTRL: return "Ctrl";
	case K_SHIFT: return "Shift";
	case K_F1: return "F1";
	case K_F2: return "F2";
	case K_F3: return "F3";
	case K_F4: return "F4";
	case K_F5: return "F5";
	case K_F6: return "F6";
	case K_F7: return "F7";
	case K_F8: return "F8";
	case K_F9: return "F9";
	case K_F10: return "F10";
	case K_F11: return "F11";
	case K_F12: return "F12";
	case K_INS: return "Insert";
	case K_DEL: return "Delete";
	case K_PGDN: return "Page Down";
	case K_PGUP: return "Page Up";
	case K_HOME: return "Home";
	case K_END: return "End";
	case K_CAPSLOCK: return "Capslock";
	case K_MWHEELDOWN: return "Wheel Down";
	case K_MWHEELUP: return "Wheel Up";
	case K_MOUSE1: return "Mouse 1";
	case K_MOUSE2: return "Mouse 2";
	case K_MOUSE3: return "Mouse 3";
	case K_MOUSE4: return "Mouse 4";
	case K_MOUSE5: return "Mouse 5";
	}
	return "Unknown Ok";
}
	
void Sakura::Menu::HudKeyBind(float& key, const char* keyname, ImVec2 size, bool old)
{
	char str[256];
	char buttonText[256];
	ImVec4 buttonColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

	if (key == -2)
	{
		for (size_t i = 0; i < 255; ++i)
		{
			if (keysmenu[i])
			{
				if (i == K_ESCAPE || i == cvar.gui_key)
				{
					key = -1;
					break;
				}
				key = static_cast<float>(i);
			}
		}
	}

	if (key == -1)
	{
		sprintf(buttonText, /*No key*/"No key");
		buttonColor = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
	}
	else if (key == -2)
	{
		sprintf(buttonText, /*Press key*/"Press key");
		buttonColor = ImVec4(1.0f, 1.0f, 0.3f, 1.0f);
	}
	else
	{
		sprintf(buttonText, /*%s*/"%s", KeyEventChar(static_cast<int>(key)));
		buttonColor = ImVec4(0.3f, 1.0f, 0.3f, 1.0f);
	}

	ImGui::Text(keyname);
	ImGui::PushStyleColor(ImGuiCol_Text, buttonColor);
	sprintf(str, /*[%s]##%s*/"[%s]##%s", buttonText, keyname);

	if (old)
	{
		if (ImGui::Button(str, size))
		{
			if (key == -1)
				key = -2;
			else
				key = -1;
		}
	}
	else
	{
		if (ImGui::Button(str, size))
		{
			if (key == -1)
				key = -2;
			else
				key = -1;
		}
	}

	ImGui::PopStyleColor();
}

void Sakura::Menu::HudMenuBind(float& key)
{
	bool clicked = false;
	static float restorekey;
	if (key != -1)
		restorekey = key;
	if (key == -1)
	{
		for (size_t i = 0; i < 255; ++i)
		{
			if (keysmenu[i])
			{
				if (i == K_MOUSE1 || i == K_ESCAPE) break;
				key = static_cast<float>(i);
			}
		}
	}
	
	if (key == -1)
	{
		ImGui::Text(/*Menu Key*/"Menu Key");
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.3f, 1.0f));
		if(ImGui::Button(/*[Press key]*/"[Press key]", ImVec2(ImGui::GetWindowSize().x - 6, 0)))
			clicked = true;
		ImGui::PopStyleColor();
	}
	else
	{
		ImGui::Text(/*Menu Key*/"Menu Key");
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 1.0f, 0.4f, 1.0f));
		char str[256];
		sprintf(str, /*[%s]*/"[%s]", KeyEventChar(static_cast<int>(key)));
		if (ImGui::Button(str, ImVec2(ImGui::GetWindowSize().x - 6, 0)))
			clicked = true;
		ImGui::PopStyleColor();
	}

	if (clicked)
	{
		if (key == -1)
			key = restorekey;
		else
			key = -1;
	}
}

int Sakura::Menu::CheckWeapon(float global, float sub)
{
	if (global == 0 && (sub == 0 || sub == 1 || sub == 2 || sub == 3 || sub == 4 || sub == 5))
	{
		if (sub == 0) return WEAPON_GLOCK18;
		if (sub == 1) return WEAPON_P228;
		if (sub == 2) return WEAPON_DEAGLE;
		if (sub == 3) return WEAPON_ELITE;
		if (sub == 4) return WEAPON_FIVESEVEN;
		if (sub == 5) return WEAPON_USP;
	}
	else if (global == 1 && (sub == 0 || sub == 1 || sub == 2 || sub == 3))
	{
		if (sub == 0) return WEAPON_AWP;
		if (sub == 1) return WEAPON_SCOUT;
		if (sub == 2) return WEAPON_G3SG1;
		if (sub == 3) return WEAPON_SG550;
	}
	else if (global == 2 && (sub == 0 || sub == 1 || sub == 2 || sub == 3 || sub == 4 || sub == 5))
	{
		if (sub == 0) return WEAPON_M4A1;
		if (sub == 1) return WEAPON_GALIL;
		if (sub == 2) return WEAPON_FAMAS;
		if (sub == 3) return WEAPON_AUG;
		if (sub == 4) return WEAPON_AK47;
		if (sub == 5) return WEAPON_SG552;
	}
	else if (global == 3 && (sub == 0 || sub == 1))
	{
		if (sub == 0) return WEAPON_XM1014;
		if (sub == 1) return WEAPON_M3;
	}
	else if (global == 4 && sub == 0)
	{
		if (sub == 0) return WEAPON_M249;
	}
	else if (global == 5 && (sub == 0 || sub == 1 || sub == 2 || sub == 3 || sub == 4))
	{
		if (sub == 0) return WEAPON_TMP;
		if (sub == 1) return WEAPON_P90;
		if (sub == 2) return WEAPON_MP5N;
		if (sub == 3) return WEAPON_MAC10;
		if (sub == 4) return WEAPON_UMP45;
	}
	else return 0;

	return 0;
}

void CheckSubSection(float& global, float& sub)
{
	if (global == 0 && sub > 5) sub = 5;
	if (global == 1 && sub > 3) sub = 3;
	if (global == 2 && sub > 5) sub = 5;
	if (global == 3 && sub > 1) sub = 1;
	if (global == 4 && sub > 0) sub = 0;
	if (global == 5 && sub > 4) sub = 4;
}

static std::vector<std::string> PageLabels(int section)
{
	std::vector<std::string> v;
	switch (section)
	{
	case 0:
		v.push_back(/*Aimbot*/"Aimbot");
		v.push_back(/*Anti Aim*/"Anti Aim");
		v.push_back(/*Fake Lag*/"Fake Lag");
		v.push_back(/*Speedhack*/"Speedhack");
		break;
	case 1:
		v.push_back(/*Aimbot*/"Aimbot");
		v.push_back(/*Triggerbot*/"Triggerbot");
		v.push_back(/*Perfect Silent*/"Perfect Silent");
		v.push_back(/*Recoil*/"Recoil");
		v.push_back(/*Knifebot*/"Knifebot");
		break;
	case 2:
		v.push_back(/*Player*/"Player");
		v.push_back(/*Local*/"Local");
		v.push_back(/*World*/"World");
		v.push_back(/*Map*/"Map");
		v.push_back(/*Skins*/"Skins");
		v.push_back(/*Removals*/"Removals");
		v.push_back(/*Sound*/"Sound");
		break;
	case 3:
		v.push_back("Movement");
		v.push_back("Players");
		v.push_back("Network");
		v.push_back("Route");
		v.push_back("Alerts");
		break;
	case 4:
		v.push_back("Theming");
		v.push_back("Effects");
		v.push_back("Global");
		v.push_back("Config");
		break;
	case 5:
		v.push_back("Scripts");
		break;
	case 6:
		v.push_back("Reported values");
		v.push_back("Command filter");
		break;
	}
	return v;
}

static std::vector<std::string> LegacyMiscLabels()
{
	return { "HNS", "Player List", "Backtrack", "Anti AFK", "SID Changer", "Route", "Notifications" };
}

static std::vector<std::string> SubTabLabelsFor(int section, int page)
{
	std::vector<std::string> v;
	if (section == 2 && page == 0)
	{
		v.push_back("Esp");
		v.push_back("Sound esp");
		v.push_back("Chams");
		v.push_back("Glow");
		v.push_back("Light");
		v.push_back("Deathmark");
		return v;
	}
	if (section == 2 && page == 1)
	{
		v.push_back("Character");
		v.push_back("Real position");
		v.push_back("Weapon");
		v.push_back("Bullet trace");
		v.push_back("Grenade trajectory");
		v.push_back("Anti screenshot");
		v.push_back("Additions");
		return v;
	}
	if (section == 2 && page == 2)
	{
		v.push_back("Esp");
		v.push_back("Light");
		v.push_back("Chams");
		v.push_back("Glow");
		return v;
	}
	return v;
}

static std::vector<std::string> WeaponGroupLabels()
{
	return { /*Pistols*/"Pistols", /*Snipers*/"Snipers", /*Rifles*/"Rifles", /*Shotguns*/"Shotguns", /*Machine guns*/"Machine guns", /*Submachine guns*/"Submachine guns" };
}

static std::vector<std::string> WeaponLabels(int group)
{
	std::vector<std::string> v;
	switch (group)
	{
	case 0:
		v.push_back(/*Glock-18*/"Glock-18");
		v.push_back(/*P-228*/"P-228");
		v.push_back(/*Desert deagle*/"Desert deagle");
		v.push_back(/*Dual berettas*/"Dual berettas");
		v.push_back(/*Five-seven*/"Five-seven");
		v.push_back(/*Usp*/"Usp");
		break;
	case 1:
		v.push_back(/*AWP*/"AWP");
		v.push_back(/*Scout*/"Scout");
		v.push_back(/*G3SG1*/"G3SG1");
		v.push_back(/*SG550*/"SG550");
		break;
	case 2:
		v.push_back(/*M4A1*/"M4A1");
		v.push_back(/*Galil*/"Galil");
		v.push_back(/*Famas*/"Famas");
		v.push_back(/*Aug*/"Aug");
		v.push_back(/*AK-47*/"AK-47");
		v.push_back(/*SG552*/"SG552");
		break;
	case 3:
		v.push_back(/*XM1014*/"XM1014");
		v.push_back(/*M3*/"M3");
		break;
	case 4:
		v.push_back(/*M249*/"M249");
		break;
	case 5:
		v.push_back(/*Tmp*/"Tmp");
		v.push_back(/*P90*/"P90");
		v.push_back(/*Mp5*/"Mp5");
		v.push_back(/*Mac10*/"Mac10");
		v.push_back(/*Ump45*/"Ump45");
		break;
	}
	return v;
}





static ImFont* RowFont() { return Sakura::Menu::Fonts::titleTabFont ? Sakura::Menu::Fonts::titleTabFont : ImGui::GetFont(); }
static ImFont* SmallFont() { return Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : RowFont(); }

static std::string ToLowerAscii(std::string s)
{
	for (char& c : s)
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
	return s;
}

static std::string NormalizeLabel(const std::string& label)
{
	std::string out;
	for (unsigned char c : label)
	{
		if (std::isalnum(c))
			out += (char)std::tolower(c);
	}
	return out;
}

static std::string ApplyLayoutAlias(const std::string& norm)
{
	if (norm == "rollmode") return "roll";
	if (norm == "infodisplaytime") return "displayinfotime";
	if (norm == "wireframetype") return "chamswireframemode";
	return norm;
}

static int CurrentPageIndex()
{
	switch (tab)
	{
	case 0: return ragebottab;
	case 1: return legitbottab;
	case 2: return visualstab;
	case 3: return misctab;
	case 4: return sakuratab;
	case 5: return luatab;
	case 6: return servertab;
	}
	return 0;
}

static void SetCurrentPageIndex(int idx)
{
	switch (tab)
	{
	case 0: ragebottab = idx; break;
	case 1: legitbottab = idx; break;
	case 2: visualstab = idx; g_visual_sub = 0; break;
	case 3: misctab = idx; break;
	case 4: sakuratab = idx; break;
	case 5: luatab = idx; break;
	case 6: servertab = idx; break;
	}
}

static const int kMiscPages[5][3] = {
	{ 0, -1, -1 }, // Movement -> HNS
	{ 1, -1, -1 }, // Players -> Player list
	{ 2, 3, 4 },   // Network -> Backtrack, Anti AFK, SID changer
	{ 5, -1, -1 }, // Route
	{ 6, -1, -1 }, // Alerts -> Notifications
};

static int MiscPageCount(int merged)
{
	int n = 0;
	for (int i = 0; i < 3; ++i)
		if (kMiscPages[merged][i] >= 0) n++;
	return n;
}

static void CallRageTab(int page)
{
	switch (page)
	{
	case 0: Sakura::Menu::Tabs::Rage::Aimbot(); break;
	case 1: Sakura::Menu::Tabs::Rage::AntiAim(); break;
	case 2: Sakura::Menu::Tabs::Rage::FakeLag(); break;
	case 3: Sakura::Menu::Tabs::Rage::Speedhack(); break;
	}
}

static void CallLegitTab(int page)
{
	switch (page)
	{
	case 0: Sakura::Menu::Tabs::Legit::Aimbot(); break;
	case 1: Sakura::Menu::Tabs::Legit::Triggerbot(); break;
	case 2: Sakura::Menu::Tabs::Legit::PerfectSilent(); break;
	case 3: Sakura::Menu::Tabs::Legit::Recoil(); break;
	case 4: Sakura::Menu::Tabs::Legit::Knifebot(); break;
	}
}

static void CallVisualsTab(int page, int sub)
{
	switch (page)
	{
	case 0:
		switch (sub)
		{
		case 0: Sakura::Menu::Tabs::Visuals::PlayerEsp(); break;
		case 1: Sakura::Menu::Tabs::Visuals::PlayerSoundEsp(); break;
		case 2: Sakura::Menu::Tabs::Visuals::PlayerChams(); break;
		case 3: Sakura::Menu::Tabs::Visuals::PlayerGlow(); break;
		case 4: Sakura::Menu::Tabs::Visuals::PlayerDynamicLight(); break;
		case 5: Sakura::Menu::Tabs::Visuals::DeathMarks(); break;
		}
		break;
	case 1:
		switch (sub)
		{
		case 0: Sakura::Menu::Tabs::Visuals::LocalCharacter(); break;
		case 1: Sakura::Menu::Tabs::Visuals::LocalRealPosition(); break;
		case 2: Sakura::Menu::Tabs::Visuals::LocalWeapon(); break;
		case 3: Sakura::Menu::Tabs::Visuals::LocalBulletTrace(); break;
		case 4: Sakura::Menu::Tabs::Visuals::LocalGrenadeTrajectory(); break;
		case 5: Sakura::Menu::Tabs::Visuals::LocalAntiScreenshot(); break;
		case 6: Sakura::Menu::Tabs::Visuals::LocalAdditions(); break;
		}
		break;
	case 2:
		switch (sub)
		{
		case 0: Sakura::Menu::Tabs::Visuals::WorldEsp(); break;
		case 1: Sakura::Menu::Tabs::Visuals::WorldLight(); break;
		case 2: Sakura::Menu::Tabs::Visuals::WorldChams(); break;
		case 3: Sakura::Menu::Tabs::Visuals::WorldGlow(); break;
		}
		break;
	case 3: Sakura::Menu::Tabs::Visuals::Map(); break;
	case 4: Sakura::Menu::Tabs::Visuals::Skins(); break;
	case 5: Sakura::Menu::Tabs::Visuals::Removals(); break;
	case 6: Sakura::Menu::Tabs::Visuals::Sound(); break;
	}
}

static void CallLegacyMisc(int page)
{
	switch (page)
	{
	case 0: Sakura::Menu::Tabs::Misc::Kreedz(); break;
	case 1: Sakura::Menu::Tabs::Misc::PlayerList(); break;
	case 2: Sakura::Menu::Tabs::Misc::Backtrack(); break;
	case 3: Sakura::Menu::Tabs::Misc::AntiAFK(); break;
	case 4: Sakura::Menu::Tabs::Misc::SidChanger(); break;
	case 5: Sakura::Menu::Tabs::Misc::Route(); break;
	case 6: Sakura::Menu::Tabs::Misc::Notify(); break;
	}
}

static void CallSakuraTab(int page)
{
	switch (page)
	{
	case 0: Sakura::Menu::Tabs::SakuraTab::Theme(); break;
	case 1: Sakura::Menu::Tabs::SakuraTab::Effects(); break;
	case 2: Sakura::Menu::Tabs::SakuraTab::Global(); break;
	case 3: Sakura::Menu::Tabs::SakuraTab::Config(); break;
	}
}

static void CallLuaTab(int page)
{
	if (page == 0)
		Sakura::Menu::Tabs::LuaTab::Scripts();
}

static void CallServerTab(int page)
{
	switch (page)
	{
	case 0: Sakura::Menu::Tabs::Server::ReportedValues(); break;
	case 1: Sakura::Menu::Tabs::Server::CommandFilter(); break;
	}
}

static void CollectCurrentPage()
{
	Ui::BeginPage();
	if (tab == 0)
	{
		CallRageTab(ragebottab);
	}
	else if (tab == 1)
	{
		CheckSubSection(cvar.menu_legit_global_section, cvar.menu_legit_sub_section);
		CallLegitTab(legitbottab);
	}
	else if (tab == 2)
	{
		CallVisualsTab(visualstab, g_visual_sub);
	}
	else if (tab == 3)
	{
		int count = MiscPageCount(misctab);
		auto labels = LegacyMiscLabels();
		for (int i = 0; i < count; ++i)
		{
			int page = kMiscPages[misctab][i];
			if (count > 1 && page < (int)labels.size())
				Ui::Heading(labels[page].c_str());
			CallLegacyMisc(page);
		}
	}
	else if (tab == 4)
	{
		CallSakuraTab(sakuratab);
	}
	else if (tab == 5)
	{
		CallLuaTab(luatab);
	}
	else if (tab == 6)
	{
		CallServerTab(servertab);
	}
}

static std::string CurrentLayoutKey()
{
	if (tab == 0)
	{
		switch (ragebottab)
		{
		case 0: return "Rage/Aimbot";
		case 1: return "Rage/Anti aim";
		case 2: return "Rage/Fake lag";
		case 3: return "Rage/Speedhack";
		}
	}
	else if (tab == 1)
	{
		switch (legitbottab)
		{
		case 0: return "Legit/Aimbot";
		case 1: return "Legit/Triggerbot";
		case 2: return "Legit/Perfect silent";
		case 3: return "Legit/Recoil";
		case 4: return "Legit/Knifebot";
		}
	}
	else if (tab == 2)
	{
		if (visualstab == 0)
		{
			switch (g_visual_sub)
			{
			case 0: return "Visuals/Player/ESP";
			case 1: return "Visuals/Player/Sound ESP";
			case 2: return "Visuals/Player/Chams";
			case 3: return "Visuals/Player/Glow";
			case 4: return "Visuals/Player/Light";
			case 5: return "Visuals/Player/Deathmark";
			}
		}
		else if (visualstab == 1)
		{
			switch (g_visual_sub)
			{
			case 0: return "Visuals/Local/Character";
			case 1: return "Visuals/Local/Real position";
			case 2: return "Visuals/Local/Weapon";
			case 3: return "Visuals/Local/Bullet trace";
			case 4: return "Visuals/Local/Grenades";
			case 5: return "Visuals/Local/Anti screenshot";
			case 6: return "Visuals/Local/Additions";
			}
		}
		else if (visualstab == 2)
		{
			switch (g_visual_sub)
			{
			case 0: return "Visuals/World/ESP";
			case 1: return "Visuals/World/Light";
			case 2: return "Visuals/World/Chams";
			case 3: return "Visuals/World/Glow";
			}
		}
		else if (visualstab == 3) return "Visuals/Map";
		else if (visualstab == 4) return "Visuals/Skins";
		else if (visualstab == 5) return "Visuals/Removals";
		else if (visualstab == 6) return "Visuals/Sound";
	}
	else if (tab == 3)
	{
		switch (misctab)
		{
		case 0: return "Misc/Movement";
		case 1: return "";
		case 2: return "Misc/Network";
		case 3: return "Misc/Route";
		case 4: return "Misc/Alerts";
		}
	}
	return "";
}

// ---------------------------------------------------------------------------
// Layout specs (placement mirrors sakura-final.html L)
// ---------------------------------------------------------------------------

struct FeatureDef
{
	std::string name;
	std::vector<std::string> children;
};

struct GroupDef
{
	std::string title;
	std::vector<FeatureDef> features;
};

static const std::vector<GroupDef>& GetLayoutSpec(const std::string& key)
{
	static const std::vector<GroupDef> empty_spec;
	static const std::vector<GroupDef> esp = {
		{ "On the player", {
			{ "Box", { "Box type", "Box fill opacity", "Static box" } },
			{ "Health", {} },
			{ "Name", {} },
			{ "Weapon name", {} },
			{ "Model name", {} },
			{ "Reload", {} },
			{ "VIP", {} },
		} },
		{ "Lines and body", {
			{ "Skeleton", {} },
			{ "Hitbox", {} },
			{ "Snaplines", { "Snaplines thickness" } },
			{ "Off-screen arrows", { "Arrow radius", "Arrow size" } },
			{ "Line of sight", { "Line of sight distance" } },
			{ "Bullet trace", {} },
		} },
		{ "Filter", {
			{ "Teammates", {} },
		} },
	};
	static const std::vector<GroupDef> rage_aimbot = {
		{ "Main", {
			{ "Enable", {} }, { "Auto fire", {} }, { "Silent aim", { "Perfect silent" } }, { "Wall", {} },
		} },
		{ "Who and where", {
			{ "Target selection", {} }, { "FOV", {} }, { "Aim team", {} }, { "Shield attack", {} },
		} },
		{ "Shooting", {
			{ "Fire type", { "Count", "Random max", "Fire delay" } }, { "Tapping mode", {} }, { "Always fire manual", {} }, { "Knife attack", {} },
		} },
		{ "Accuracy", {
			{ "No spread", { "Spread method" } }, { "No recoil", {} },
		} },
		{ "Advanced", {
			{ "Draw aim", {} }, { "Bypass trace", {} },
		} },
	};
	static const std::vector<GroupDef> rage_antiaim = {
		{ "General", {
			{ "Enable", {} }, { "Pitch", {} }, { "Edge", {} }, { "Roll|toggle", { "Static roll", "Roll mode|combo", "Roll while running" } },
		} },
		{ "Standing and running", {
			{ "Yaw", { "Static yaw", "Yaw while running" } },
		} },
		{ "Jitter", {
			{ "Custom jitter yaw", { "Yaw jitter angle", "Yaw jitter variance" } },
		} },
	};
	static const std::vector<GroupDef> legit_aimbot = {
		{ "Main", {
			{ "Enable", {} }, { "FOV", {} }, { "Smooth", {} },
		} },
		{ "Humanize", {
			{ "Humanize", {} }, { "Reaction time", {} }, { "Block attack after kill", {} },
		} },
		{ "Speed", {
			{ "Auto aim speed", {} }, { "Speed scale FOV", {} },
		} },
		{ "Conditions", {
			{ "Aim team", {} }, { "Flash check|toggle", { "Flash check|slider" } }, { "Demochecker bypass", {} },
		} },
		{ "Advanced", {
			{ "Draw aim", {} }, { "Fast zoom", {} }, { "Fast switch", {} }, { "Bypass trace", {} },
		} },
	};
	static const std::vector<GroupDef> legit_trigger = {
		{ "Trigger", {
			{ "Enable", {} }, { "Trigger team", {} }, { "Hitbox", {} }, { "Only zoom", {} }, { "Wall", {} },
		} },
		{ "Firing", {
			{ "Fire type", { "Count", "Random max", "Fire delay" } }, { "Accuracy boost", {} }, { "Draw aim", {} }, { "Bypass trace", {} },
		} },
	};
	static const std::vector<GroupDef> movement = {
		{ "Jumping", {
			{ "Bunnyhop", { "Bhop frames on ground", "Bhop ideal percentage" } }, { "Jump bug", { "Jump bug auto" } }, { "Fast run", {} },
		} },
		{ "Strafing", {
			{ "Strafe", { "Strafe perfect silent" } }, { "Ground strafe", { "Stand-up ground strafe", "SGS ground origin" } },
		} },
		{ "Info", {
			{ "HNS info window", { "Info display time" } }, { "Frame skip", { "Frame skip count" } },
		} },
	};
	static const std::vector<GroupDef> character = {
		{ "Look", {
			{ "Light", {} }, { "Glow", { "Glow thickness" } }, { "Model", {} }, { "Chams", { "Chams wireframe", "Wireframe type", "Wireframe point size", "Wireframe line width" } },
		} },
		{ "Camera", {
			{ "Third person", { "Third person back", "Third person up" } },
		} },
	};
	static const std::vector<GroupDef> rage_fakelag = {
		{ "General", {
			{ "Enable", {} }, { "Fakelag While Shooting", {} },
		} },
		{ "Choking", {
			{ "Fakelag Type", {} }, { "Fakelag Limit", {} }, { "Fakelag Variance", {} },
		} },
		{ "Movement", {
			{ "Fakelag Move", {} },
		} },
	};
	static const std::vector<GroupDef> rage_speedhack = {
		{ "Main", {
			{ "Enable", {} }, { "Auto Direction", {} }, { "Auto Jump", {} },
		} },
		{ "Tuning", {
			{ "Speed", {} },
		} },
	};
	static const std::vector<GroupDef> legit_perfect_silent = {
		{ "Main", {
			{ "Enable", {} }, { "Draw FOV", {} },
		} },
		{ "Conditions", {
			{ "Enable no spread", {} }, { "FOV", {} },
		} },
	};
	static const std::vector<GroupDef> legit_recoil = {
		{ "Compensation", {
			{ "Pitch", {} }, { "Yaw", {} },
		} },
		{ "Adjustment", {
			{ "Additional Fov Percent", {} }, { "Additional Smooth Percent", {} }, { "After Shoots", {} },
		} },
		{ "Accuracy", {
			{ "Accuracy Boost", {} },
		} },
	};
	static const std::vector<GroupDef> legit_knifebot = {
		{ "Main", {
			{ "Enable", {} }, { "Knife Team", {} }, { "Knife Attack Method", {} }, { "Hitbox", {} },
		} },
		{ "Targeting", {
			{ "Field Of View", {} }, { "Slash Distance", {} }, { "Stab Distance", {} },
		} },
		{ "Extras", {
			{ "Silent", { "Perfect Silent" } }, { "Bypass Trace", {} }, { "Draw Aim", {} },
		} },
	};
	static const std::vector<GroupDef> player_sound_esp = {
		{ "Main", {
			{ "Enable sound esp", {} },
		} },
		{ "Appearance", {
			{ "Segments", {} }, { "Segment thickness", {} }, { "Radius", {} },
		} },
	};
	static const std::vector<GroupDef> player_chams = {
		{ "Main", {
			{ "Chams", {} }, { "Chams Wall", {} },
		} },
		{ "Wireframe", {
			{ "Chams Wireframe", { "Wireframe Type", "Wireframe point size", "Wireframe line width" } },
		} },
	};
	static const std::vector<GroupDef> player_glow = {
		{ "Main", {
			{ "Enable glow", { "Glow thickness" } },
		} },
	};
	static const std::vector<GroupDef> player_light = {
		{ "Main", {
			{ "Enable light", {} }, { "Enable dlight", {} },
		} },
		{ "Dynamic light", {
			{ "DLight Impulse", {} }, { "DLight Radius", {} }, { "DLight Impulse Fading speed", {} },
		} },
	};
	static const std::vector<GroupDef> player_deathmark = {
		{ "Main", {
			{ "Enable", {} }, { "Glow", { "Glow thickness" } },
		} },
		{ "Appearance", {
			{ "Stays", {} }, { "Transparency", {} },
		} },
	};
	static const std::vector<GroupDef> local_real_position = {
		{ "Main", {
			{ "Enable", {} }, { "Light", {} },
		} },
		{ "Chams", {
			{ "Chams", {} }, { "Chams Wireframe", { "Wireframe Type", "Wireframe point size", "Wireframe line width" } },
		} },
	};
	static const std::vector<GroupDef> local_weapon = {
		{ "Look", {
			{ "Light", {} }, { "Glow", { "Glow Thickness" } }, { "HitBox", {} },
		} },
		{ "Weapon", {
			{ "Field of View", {} }, { "No animation", {} },
		} },
		{ "Chams", {
			{ "Chams", {} }, { "Chams Wireframe", { "Chams Wireframe Type", "Wireframe point size", "Wireframe line width" } },
		} },
	};
	static const std::vector<GroupDef> local_bullet_trace = {
		{ "Main", {
			{ "Enable bullet trace", { "Bullet Trace Thickness", "Bullet Trace Life" } },
		} },
	};
	static const std::vector<GroupDef> local_grenades = {
		{ "Main", {
			{ "Enable grenade trajectory", { "Trace type" } },
		} },
	};
	static const std::vector<GroupDef> local_anti_screenshot = {
		{ "Main", {
			{ "Enable anti screenshot", { "Minmodels command" } },
		} },
	};
	static const std::vector<GroupDef> local_additions = {
		{ "Screen", {
			{ "Draw FOV", {} }, { "Crosshair", {} }, { "Colored hud", {} },
		} },
		{ "Spread", {
			{ "Visual no spread", { "Visual no spread strength" } },
		} },
	};
	static const std::vector<GroupDef> world_esp = {
		{ "On the object", {
			{ "Box", { "Box Type", "Box fill opacity" } }, { "Model Name", {} }, { "Owner Name", {} }, { "Bone", {} }, { "Hitbox", {} },
		} },
	};
	static const std::vector<GroupDef> world_light = {
		{ "Main", {
			{ "Light", {} },
		} },
	};
	static const std::vector<GroupDef> world_chams = {
		{ "Main", {
			{ "Chams", {} }, { "Chams Wall", {} },
		} },
		{ "Wireframe", {
			{ "Chams Wireframe", { "Chams Wireframe Type", "Wireframe point size", "Wireframe line width" } },
		} },
	};
	static const std::vector<GroupDef> world_glow = {
		{ "Main", {
			{ "Glow", { "Glow thickness" } },
		} },
	};
	static const std::vector<GroupDef> map_tab = {
		{ "Radar", {
			{ "Enable radar", { "Zoom", "Point size" } },
		} },
		{ "Light", {
			{ "Light", {} },
		} },
		{ "Fog", {
			{ "Fog", { "Fog density" } },
		} },
	};
	static const std::vector<GroupDef> removals = {
		{ "Screen", {
			{ "No Flash", {} }, { "No Smoke", {} }, { "No Scope", {} }, { "Hud Clear", {} }, { "Block motd", {} },
		} },
		{ "Models", {
			{ "No Hands", {} }, { "No teammates", {} },
		} },
	};
	static const std::vector<GroupDef> sound = {
		{ "Fire sounds", {
			{ "Fire sounds volume|toggle", { "Fire sounds volume|slider", "Fire sounds pitch" } },
		} },
	};
	static const std::vector<GroupDef> visuals_menu = {
		{ "Weather", {
			{ "Enable raining", { "Raining type", "Raining count", "Raining speed multipler" } },
		} },
		{ "Menu", {
			{ "Menu background opacity", {} },
		} },
	};
	static const std::vector<GroupDef> misc_keys = {
		{ "Menu", {
			{ "Menu Key", {} },
		} },
		{ "Movement", {
			{ "Bhop Key", {} }, { "Fastrun Key", {} }, { "Gstrafe Key", {} }, { "Jumpbug Key", {} }, { "Strafe Key", {} }, { "Strafe Toggle Key", {} }, { "Speedhack Key", {} }, { "Thirdperson Key", {} },
		} },
		{ "Combat", {
			{ "Legit Fire Key", {} }, { "Triggerbot Key", {} }, { "Rage Auto Fire Key", {} },
		} },
	};
	static const std::vector<GroupDef> misc_network = {
		{ "Backtrack", {
			{ "Enable", {} }, { "Light", {} }, { "Latency", {} }, { "Chams", {} }, { "Chams Wireframe", { "Chams Wireframe Type", "Wireframe point size", "Wireframe line width" } },
		} },
		{ "Anti AFK", {
			{ "Enable anti afk", { "Time", "Yaw degree" } },
		} },
		{ "SID changer", {
			{ "Steam ID Method", {} }, { "@custom", {} }, { "SID:", {} },
		} },
	};
	static const std::vector<GroupDef> misc_route = {
		{ "Main", {
			{ "Enable", {} }, { "Draw Route", {} }, { "Visual While Rushing", {} },
		} },
		{ "Path", {
			{ "Direction Steps", {} }, { "Jump Steps", {} }, { "Route Mode", {} },
		} },
		{ "Actions", {
			{ "Start", {} }, { "Stop", {} }, { "Add Point", {} }, { "Clear", {} }, { "Save", {} }, { "Load", {} },
		} },
	};
	static const std::vector<GroupDef> misc_alerts = {
		{ "Main", {
			{ "Enable", {} }, { "No background", {} }, { "Weapon name on pickup", {} },
		} },
		{ "Placement", {
			{ "Fade time", {} }, { "X Position", {} }, { "Y Position", {} }, { "Center", {} },
		} },
	};
	static const std::vector<GroupDef> misc_config = {
		{ "Config", {
			{ "@custom", {} }, { "Config name", {} }, { "Create", {} }, { "Load config", {} }, { "Save Config", {} }, { "Reload Config", {} }, { "Make Config Default", {} }, { "Auto config save", {} },
		} },
		{ "Actions", {
			{ "Reload Lua", {} }, { "Unload", {} },
		} },
		{ "Info", {
			{ "@custom", {} },
		} },
	};
	if (key == "Visuals/Player/ESP") return esp;
	if (key == "Rage/Aimbot") return rage_aimbot;
	if (key == "Rage/Anti aim") return rage_antiaim;
	if (key == "Legit/Aimbot") return legit_aimbot;
	if (key == "Legit/Triggerbot") return legit_trigger;
	if (key == "Misc/Movement") return movement;
	if (key == "Visuals/Local/Character") return character;
	if (key == "Rage/Fake lag") return rage_fakelag;
	if (key == "Rage/Speedhack") return rage_speedhack;
	if (key == "Legit/Perfect silent") return legit_perfect_silent;
	if (key == "Legit/Recoil") return legit_recoil;
	if (key == "Legit/Knifebot") return legit_knifebot;
	if (key == "Visuals/Player/Sound ESP") return player_sound_esp;
	if (key == "Visuals/Player/Chams") return player_chams;
	if (key == "Visuals/Player/Glow") return player_glow;
	if (key == "Visuals/Player/Light") return player_light;
	if (key == "Visuals/Player/Deathmark") return player_deathmark;
	if (key == "Visuals/Local/Real position") return local_real_position;
	if (key == "Visuals/Local/Weapon") return local_weapon;
	if (key == "Visuals/Local/Bullet trace") return local_bullet_trace;
	if (key == "Visuals/Local/Grenades") return local_grenades;
	if (key == "Visuals/Local/Anti screenshot") return local_anti_screenshot;
	if (key == "Visuals/Local/Additions") return local_additions;
	if (key == "Visuals/World/ESP") return world_esp;
	if (key == "Visuals/World/Light") return world_light;
	if (key == "Visuals/World/Chams") return world_chams;
	if (key == "Visuals/World/Glow") return world_glow;
	if (key == "Visuals/Map") return map_tab;
	if (key == "Visuals/Removals") return removals;
	if (key == "Visuals/Sound") return sound;
	if (key == "Visuals/Menu") return visuals_menu;
	if (key == "Misc/Keys") return misc_keys;
	if (key == "Misc/Network") return misc_network;
	if (key == "Misc/Route") return misc_route;
	if (key == "Misc/Alerts") return misc_alerts;
	if (key == "Misc/Config") return misc_config;
	return empty_spec;
}

static int RequiredTypeFromSuffix(const std::string& suffix)
{
	if (suffix == "toggle") return (int)Ui::ItemType::Toggle;
	if (suffix == "slider") return (int)Ui::ItemType::Slider;
	if (suffix == "combo") return (int)Ui::ItemType::Combo;
	if (suffix == "button") return (int)Ui::ItemType::Button;
	if (suffix == "keybind") return (int)Ui::ItemType::Keybind;
	if (suffix == "color") return (int)Ui::ItemType::Color;
	if (suffix == "input") return (int)Ui::ItemType::Input;
	return -1;
}

static int TakeFromPool(std::vector<int>& pool, const std::vector<Ui::Item>& items, const std::string& spec)
{
	std::string raw = spec;

	if (raw == "@custom")
	{
		for (size_t k = 0; k < pool.size(); ++k)
		{
			int idx = pool[k];
			if (items[idx].type == Ui::ItemType::Custom)
			{
				pool.erase(pool.begin() + k);
				return idx;
			}
		}
		return -1;
	}

	int req_type = -1;
	size_t bar = raw.find('|');
	if (bar != std::string::npos)
	{
		req_type = RequiredTypeFromSuffix(raw.substr(bar + 1));
		raw = raw.substr(0, bar);
	}
	std::string raw_norm = NormalizeLabel(raw);
	std::string alias_norm = ApplyLayoutAlias(raw_norm);
	std::vector<std::string> targets;
	targets.push_back(raw_norm);
	if (alias_norm != raw_norm)
		targets.push_back(alias_norm);
	auto ok_type = [&](int idx) { return req_type < 0 || (int)items[idx].type == req_type; };

	for (int pass = 0; pass < 2; ++pass)
	{
		for (const std::string& target : targets)
		{
			for (size_t k = 0; k < pool.size(); ++k)
			{
				int idx = pool[k];
				if (!ok_type(idx))
					continue;
				std::string norm = NormalizeLabel(items[idx].label);
				bool match = (norm == target);
				if (!match && pass == 1 && target.size() >= 4 && norm.size() >= target.size() && norm.compare(0, target.size(), target) == 0)
					match = true;
				if (match)
				{
					pool.erase(pool.begin() + k);
					return idx;
				}
			}
		}
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Block model
// ---------------------------------------------------------------------------

struct Block
{
	enum Kind { Heading, Row } kind = Row;
	std::string title;
	const Ui::Item* item = nullptr;
	bool indent = false;
	std::string note;
	std::string match;
	std::string summary;
	std::string open_key;
	bool summary_open = false;
	bool expanded = false;
	float open_progress = 0.0f;
	float height = 39.0f;
	float row_height = 39.0f;
	float alpha = 1.0f;
	std::vector<Block> children;
};

static void ToggleOpen(const std::string& key)
{
	if (key.empty())
		return;
	auto it = g_open_keys.find(key);
	if (it == g_open_keys.end())
		g_open_keys.insert(key);
	else
		g_open_keys.erase(it);
}

static Block MakeRowBlock(const Ui::Item* item, bool indent, const std::string& note, const std::string& open_key)
{
	Block b;
	b.kind = Block::Row;
	b.item = item;
	b.indent = indent;
	b.note = note;
	b.open_key = open_key;
	b.row_height = (item->type == Ui::ItemType::Custom) ? item->height : Ui::RowHeight();
	b.height = b.row_height;
	return b;
}

static void BuildLayoutBlocks(const std::vector<Ui::Item>& items, const std::string& layout_key, std::vector<Block>& out)
{
	const auto& spec = GetLayoutSpec(layout_key);
	if (spec.empty())
	{
		for (const Ui::Item& it : items)
		{
			if (it.type == Ui::ItemType::Heading)
			{
				Block b;
				b.kind = Block::Heading;
				b.title = it.label;
				b.height = Ui::HeadingHeight();
				out.push_back(std::move(b));
			}
			else
			{
				out.push_back(MakeRowBlock(&it, false, "", ""));
			}
		}
		return;
	}

	std::vector<int> pool;
	pool.reserve(items.size());
	for (int i = 0; i < (int)items.size(); ++i)
		if (items[i].type != Ui::ItemType::Heading)
			pool.push_back(i);

	bool any_group = false;
	for (const GroupDef& group : spec)
	{
		std::vector<Block> gblocks;
		for (const FeatureDef& feat : group.features)
		{
			int idx = TakeFromPool(pool, items, feat.name);
			if (idx < 0)
				continue;
			const Ui::Item* parent = &items[idx];
			std::vector<int> child_indices;
			for (const std::string& child_spec : feat.children)
			{
				int ci = TakeFromPool(pool, items, child_spec);
				if (ci >= 0)
					child_indices.push_back(ci);
			}
			Block parent_block = MakeRowBlock(parent, false, "", layout_key + "|" + parent->label);
			if (!child_indices.empty())
			{
				parent_block.summary = std::to_string(child_indices.size()) + (child_indices.size() > 1 ? " options" : " option");
				parent_block.expanded = g_open_keys.count(parent_block.open_key) > 0;
				parent_block.summary_open = parent_block.expanded;
				float children_height = 0.0f;
				for (int ci : child_indices)
				{
					Block child = MakeRowBlock(&items[ci], true, "", "");
					children_height += child.row_height;
					parent_block.children.push_back(std::move(child));
				}
				parent_block.open_progress = GroupOpenAnim(parent_block.open_key, parent_block.expanded);
				for (Block& child : parent_block.children)
					child.alpha = parent_block.open_progress;
				parent_block.height = parent_block.row_height + children_height * parent_block.open_progress;
			}
			gblocks.push_back(std::move(parent_block));
		}
		if (!gblocks.empty())
		{
			if (!group.title.empty())
			{
				Block h;
				h.kind = Block::Heading;
				h.title = group.title;
				h.height = Ui::HeadingHeight();
				out.push_back(std::move(h));
			}
			for (Block& b : gblocks)
				out.push_back(std::move(b));
			any_group = true;
		}
	}
	if (!pool.empty())
	{
		if (any_group)
		{
			Block h;
			h.kind = Block::Heading;
			h.title = "More";
			h.height = Ui::HeadingHeight();
			out.push_back(std::move(h));
		}
		for (int idx : pool)
			out.push_back(MakeRowBlock(&items[idx], false, "", ""));
	}
}

// ---------------------------------------------------------------------------
// Search
// ---------------------------------------------------------------------------

struct SearchEntry
{
	Ui::Item item;
	std::string note;
};

static std::vector<SearchEntry> CollectSearchEntries(const char* query)
{
	std::vector<SearchEntry> results;
	std::string needle = ToLowerAscii(query ? query : "");
	if (needle.empty())
		return results;

	auto append_items = [&](const std::string& note)
	{
		for (const Ui::Item& it : Ui::Items())
		{
			if (it.type == Ui::ItemType::Heading || it.type == Ui::ItemType::Custom)
				continue;
			if (it.label.empty())
				continue;
			std::string label = ToLowerAscii(it.label);
			if (label.find(needle) != std::string::npos)
			{
				SearchEntry e;
				e.item = it;
				e.note = note;
				results.push_back(std::move(e));
			}
		}
	};

	// Rage
	{
		auto pages = PageLabels(0);
		for (int i = 0; i < (int)pages.size(); ++i)
		{
			Ui::BeginPage();
			CallRageTab(i);
			append_items("Rage, " + pages[i]);
		}
	}
	// Legit
	{
		auto pages = PageLabels(1);
		for (int i = 0; i < (int)pages.size(); ++i)
		{
			Ui::BeginPage();
			CallLegitTab(i);
			append_items("Legit, " + pages[i]);
		}
	}
	// Visuals
	{
		auto pages = PageLabels(2);
		for (int i = 0; i < (int)pages.size(); ++i)
		{
			if (i <= 2)
			{
				auto subs = SubTabLabelsFor(2, i);
				for (int s = 0; s < (int)subs.size(); ++s)
				{
					Ui::BeginPage();
					CallVisualsTab(i, s);
					append_items("Visuals, " + subs[s]);
				}
			}
			else
			{
				Ui::BeginPage();
				CallVisualsTab(i, 0);
				append_items("Visuals, " + pages[i]);
			}
		}
	}
	// Misc (legacy pages individually)
	{
		auto labels = LegacyMiscLabels();
		for (int i = 0; i < (int)labels.size(); ++i)
		{
			Ui::BeginPage();
			CallLegacyMisc(i);
			append_items("Misc, " + labels[i]);
		}
	}
	// Misc Players is custom-drawn; expose its controls to search directly.
	{
		auto add_search = [&](Ui::Item item)
		{
			if (item.label.empty())
				return;
			if (ToLowerAscii(item.label).find(needle) != std::string::npos)
			{
				SearchEntry e;
				e.item = std::move(item);
				e.note = "Misc, Players";
				results.push_back(std::move(e));
			}
		};
		{
			Ui::Item item;
			item.type = Ui::ItemType::Toggle;
			item.label = "Don't draw players set to Off";
			item.value = &cvar.visual_idhook_only;
			add_search(std::move(item));
		}
		{
			Ui::Item item;
			item.type = Ui::ItemType::Button;
			item.label = "Attack all";
			item.action = [] { cvar.aim_id_mode = IDHOOK_ATTACK_ALL; };
			add_search(std::move(item));
		}
		{
			Ui::Item item;
			item.type = Ui::ItemType::Button;
			item.label = "On first";
			item.action = [] { cvar.aim_id_mode = IDHOOK_ATTACK_ON_DONT_ATTACK_OFF; };
			add_search(std::move(item));
		}
		{
			Ui::Item item;
			item.type = Ui::ItemType::Button;
			item.label = "Only On";
			item.action = [] { cvar.aim_id_mode = IDHOOK_ATTACK_ON; };
			add_search(std::move(item));
		}
		{
			Ui::Item item;
			item.type = Ui::ItemType::Button;
			item.label = "Clear marks";
			item.action = [] { IdHook::ClearPlayer(); };
			add_search(std::move(item));
		}
	}
	// Sakura
	{
		auto pages = PageLabels(4);
		for (int i = 0; i < (int)pages.size(); ++i)
		{
			Ui::BeginPage();
			CallSakuraTab(i);
			append_items("Sakura, " + pages[i]);
		}
	}
	// Lua
	{
		Ui::BeginPage();
		CallLuaTab(0);
		append_items("Lua, Scripts");
	}
	return results;
}

// ---------------------------------------------------------------------------
// Rendering the list
// ---------------------------------------------------------------------------

static void PushListStyle()
{
	const float alpha = Ui::CurrentAlpha();
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.125f, 0.098f, 0.149f, 0.35f * alpha));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImGui::GetColorU32(ImVec4(0.227f, 0.157f, 0.220f, alpha)));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImGui::GetColorU32(ImVec4(0.30f, 0.21f, 0.29f, alpha)));
	ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, Ui::AccentColor(0.85f * alpha));
}

static void PopListStyle()
{
	ImGui::PopStyleColor(5);
	ImGui::PopStyleVar(3);
}

static void DrawBlockChildren(const Block& b, const int id_base, const ImVec2& row_pos, const float width)
{
	if (b.children.empty() || b.open_progress <= 0.001f)
		return;

	float total_h = 0.0f;
	for (const Block& child : b.children)
		total_h += child.row_height;

	const float visible_h = total_h * b.open_progress;
	if (visible_h <= 0.5f)
		return;

	ImGui::PushClipRect(
		ImVec2(row_pos.x, row_pos.y + b.row_height - 1.0f),
		ImVec2(row_pos.x + width, row_pos.y + b.row_height + visible_h), true);

	float y = row_pos.y + b.row_height;
	for (int ci = 0; ci < (int)b.children.size(); ++ci)
	{
		const Block& child = b.children[ci];
		if (child.item)
		{
			const ImVec2 cpos(row_pos.x, y);
			ImGui::SetCursorScreenPos(cpos);
			Ui::RowOptions opts;
			opts.indent = child.indent;
			opts.alpha = child.alpha;
			Ui::DrawRow(*child.item, id_base + ci, cpos, width, opts);
		}
		y += child.row_height;
	}

	ImGui::PopClipRect();
}

static void RenderSingleColumn(const std::vector<Block>& blocks, float x, float y, float w, float h, float slide_x)
{
	ImGui::SetCursorPos(ImVec2(x + slide_x, y));
	PushListStyle();
	if (ImGui::BeginChild("##menu_list_single", ImVec2(w, h), false, ImGuiWindowFlags_NoBackground))
	{
		ImGui::PushFont(RowFont());
		ImVec2 win_pos = ImGui::GetWindowPos();
		ImVec2 content_pos(win_pos.x - ImGui::GetScrollX(), win_pos.y - ImGui::GetScrollY());
		float local_y = 0.0f;
		for (int i = 0; i < (int)blocks.size(); ++i)
		{
			const Block& b = blocks[i];
			ImVec2 row_pos(content_pos.x, content_pos.y + local_y);
			ImGui::SetCursorScreenPos(row_pos);
			float row_w = ImGui::GetContentRegionAvail().x;
			if (row_w < 20.0f) row_w = w - 8.0f;
			if (b.kind == Block::Heading)
			{
				Ui::DrawHeading(b.title.c_str(), row_pos);
			}
			else if (b.item)
			{
				Ui::RowOptions opts;
				opts.indent = b.indent;
				opts.note = b.note.empty() ? nullptr : b.note.c_str();
				opts.summary = b.summary.empty() ? nullptr : b.summary.c_str();
				opts.match = b.match.empty() ? nullptr : b.match.c_str();
				opts.summary_open = b.summary_open;
				opts.alpha = b.alpha;
				Ui::DrawRow(*b.item, i, row_pos, row_w, opts);
				if (opts.summary_clicked && !b.open_key.empty())
					ToggleOpen(b.open_key);
				DrawBlockChildren(b, 10000 + i * 32, row_pos, row_w);
			}
			local_y += b.height;
		}
		ImGui::SetCursorScreenPos(ImVec2(content_pos.x, content_pos.y + local_y));
		ImGui::Dummy(ImVec2(1, 1));
		ImGui::PopFont();
	}
	ImGui::EndChild();
	PopListStyle();
}

struct PlaceInfo
{
	int col = 0;
	float y = 0.0f;
};

static void RenderTwoColumns(const std::vector<Block>& blocks, float x, float y, float w, float h, float slide_x)
{
	if (blocks.empty())
		return;
	const float gap = 28.0f;
	const float scroll_w = 6.0f;
	int n = (int)blocks.size();
	std::vector<PlaceInfo> places(n);
	bool overflow = false;
	float col_w = (w - gap) * 0.5f;
	int col = 0;
	float cy = 0.0f;
	for (int i = 0; i < n; ++i)
	{
		float bh = blocks[i].height;
		if (bh > h + 0.01f)
			overflow = true;
		if (blocks[i].kind == Block::Heading && cy > 0.0f && i + 1 < n)
		{
			float nh = blocks[i + 1].height;
			if (cy + bh + nh > h + 0.01f)
			{
				col++;
				cy = 0.0f;
				if (col > 1) { overflow = true; break; }
			}
		}
		if (cy + bh > h + 0.01f && cy > 0.0f)
		{
			col++;
			cy = 0.0f;
			if (col > 1) { overflow = true; break; }
		}
		places[i] = { col, cy };
		cy += bh;
	}

	bool scroll = overflow;
	float content_h = h;
	if (overflow)
	{
		scroll = true;
		col_w = (w - scroll_w - gap) * 0.5f;
		float total = 0.0f;
		for (const Block& b : blocks)
			total += b.height;
		float target = total * 0.5f;
		col = 0;
		cy = 0.0f;
		float heights[2] = { 0.0f, 0.0f };
		for (int i = 0; i < n; ++i)
		{
			float bh = blocks[i].height;
			if (col == 0)
			{
				if (blocks[i].kind == Block::Heading && cy > 0.0f && i + 1 < n)
				{
					float nh = blocks[i + 1].height;
					if (cy + bh + nh > target)
					{
						col = 1;
						cy = 0.0f;
					}
				}
				if (col == 0 && cy + bh > target && cy > 0.0f)
				{
					col = 1;
					cy = 0.0f;
				}
			}
			places[i] = { col, cy };
			cy += bh;
			heights[col] = cy;
		}
		content_h = ImMax(heights[0], heights[1]);
	}

	ImGui::SetCursorPos(ImVec2(x + slide_x, y));
	PushListStyle();
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground;
	if (!scroll)
		flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
	if (ImGui::BeginChild("##menu_list_two", ImVec2(w, h), false, flags))
	{
		ImGui::PushFont(RowFont());
		ImVec2 win_pos = ImGui::GetWindowPos();
		ImVec2 content_pos(win_pos.x - ImGui::GetScrollX(), win_pos.y - ImGui::GetScrollY());
		for (int i = 0; i < (int)blocks.size(); ++i)
		{
			const Block& b = blocks[i];
			ImVec2 pos(content_pos.x + places[i].col * (col_w + gap), content_pos.y + places[i].y);
			if (b.kind == Block::Heading)
			{
				Ui::DrawHeading(b.title.c_str(), pos);
			}
			else if (b.item)
			{
				Ui::RowOptions opts;
				opts.indent = b.indent;
				opts.note = b.note.empty() ? nullptr : b.note.c_str();
				opts.summary = b.summary.empty() ? nullptr : b.summary.c_str();
				opts.match = b.match.empty() ? nullptr : b.match.c_str();
				opts.summary_open = b.summary_open;
				opts.alpha = b.alpha;
				Ui::DrawRow(*b.item, i, pos, col_w, opts);
				if (opts.summary_clicked && !b.open_key.empty())
					ToggleOpen(b.open_key);
				DrawBlockChildren(b, 10000 + i * 32, pos, col_w);
			}
		}
		if (scroll)
		{
			ImGui::SetCursorScreenPos(ImVec2(content_pos.x, content_pos.y + content_h));
			ImGui::Dummy(ImVec2(1, 1));
		}
		ImGui::PopFont();
	}
	ImGui::EndChild();
	PopListStyle();
}

// ---------------------------------------------------------------------------
// Preview panel (Visuals > Player)
// ---------------------------------------------------------------------------

static void DrawPreviewPanel(ImVec2 root_pos, float x, float y, float w, float h)
{
	const float alpha = Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 pmin(root_pos.x + x, root_pos.y + y);
	ImVec2 pmax(pmin.x + w, pmin.y + h);
	dl->AddRectFilled(pmin, pmax, ImGui::GetColorU32(ImVec4(0.125f, 0.098f, 0.149f, alpha)), 12.0f);
	dl->PushClipRect(pmin, pmax, true);

	ImFont* bold = RowFont();
	ImFont* small_font = SmallFont();
	float bfs = bold->FontSize;
	float sfs = small_font->FontSize;

	ImVec2 pv_sz = bold->CalcTextSizeA(bfs, FLT_MAX, 0.0f, "Preview");
	dl->AddText(bold, bfs, ImVec2(pmin.x + 14.0f, pmin.y + 12.0f), Ui::TextColor(alpha), "Preview");
	const char* previewTargetLabel = visualstab == 0 ? "Enemy" : (visualstab == 1 ? "Local" : "World");
	ImVec2 enemy_sz = small_font->CalcTextSizeA(sfs, FLT_MAX, 0.0f, previewTargetLabel);
	dl->AddText(small_font, sfs, ImVec2(pmax.x - 14.0f - enemy_sz.x, pmin.y + 12.0f + (bfs - sfs) * 0.5f), Ui::MutedColor(alpha), previewTargetLabel);

	float svg_x = pmin.x + (w - 220.0f) * 0.5f;
	float svg_y = pmin.y + 12.0f + 18.0f;
	auto S = [&](float sx, float sy) { return ImVec2(svg_x + sx, svg_y + sy); };

	static bool previewDragging = false;
	const bool previewLeftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
	const bool previewHovered = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(S(0, 0), S(220, 350));
	if (!previewLeftDown)
		previewDragging = false;
	if (previewHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
		{
			Sakura::Preview3D::ResetCamera();
			previewDragging = false;
		}
		else
			previewDragging = true;
	}
	if (previewDragging && previewLeftDown)
	{
		const ImVec2 mouseDelta = ImGui::GetIO().MouseDelta;
		if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f)
			Sakura::Preview3D::RotateCamera(mouseDelta.x, mouseDelta.y);
	}

	const ImU32 body_col = ImGui::GetColorU32(ImVec4(0.290f, 0.239f, 0.322f, alpha));
	const ImU32 white = ImGui::GetColorU32(ImVec4(1, 1, 1, alpha));
	const ImU32 box_col = UiColor(cvar.visual_box_color_tt, alpha);
	const ImU32 skeleton_col = UiColor(cvar.skeleton_player_bone_color_tt, alpha);
	const ImU32 hitbox_col = UiColor(cvar.skeleton_player_hitbox_color_tt, alpha);
	const ImU32 snapline_col = UiColor(cvar.visual_lines_color_tt, alpha);
	const ImU32 los_col = UiColor(cvar.visual_line_of_sight_color, alpha);
	const ImU32 trace_col = box_col;
	const ImU32 health_col = ImGui::GetColorU32(ImVec4(0.49f, 0.863f, 0.604f, alpha));
	const ImU32 reload_col = ImGui::GetColorU32(ImVec4(1.0f, 0.82f, 0.40f, alpha));

	// 3D offscreen player preview with 2D silhouette fallback
	const bool hasPreviewTexture = Sakura::Preview3D::HasTexture();
	if (hasPreviewTexture)
	{
		const ImTextureID previewTexture = reinterpret_cast<ImTextureID>(static_cast<DWORD_PTR>(Sakura::Preview3D::GetTextureId()));
		dl->AddImage(previewTexture, S(0, 0), S(220, 350), ImVec2(0, 1), ImVec2(1, 0), ImGui::GetColorU32(ImVec4(1, 1, 1, alpha)));
	}
	else
	{
		dl->AddCircleFilled(S(110, 75), 24.0f, body_col, 32);
		ImVec2 torso[] = { S(77, 104), S(143, 104), S(131, 224), S(89, 224) };
		ImVec2 rArm[] = { S(143, 104), S(157, 204), S(135, 204), S(131, 154) };
		ImVec2 lArm[] = { S(77, 104), S(63, 204), S(85, 204), S(89, 154) };
		ImVec2 rLeg[] = { S(110, 244), S(131, 224), S(139, 340), S(113, 340) };
		ImVec2 lLeg[] = { S(110, 244), S(89, 224), S(81, 340), S(107, 340) };
		dl->AddConvexPolyFilled(torso, 4, body_col);
		dl->AddConvexPolyFilled(rArm, 4, body_col);
		dl->AddConvexPolyFilled(lArm, 4, body_col);
		dl->AddConvexPolyFilled(rLeg, 4, body_col);
		dl->AddConvexPolyFilled(lLeg, 4, body_col);
	}

	auto centered = [&](const char* text, float cx, float baseline_y, ImU32 col)
	{
		ImVec2 tsz = small_font->CalcTextSizeA(sfs, FLT_MAX, 0.0f, text);
		dl->AddText(small_font, sfs, ImVec2(svg_x + cx - tsz.x * 0.5f, svg_y + baseline_y - tsz.y + 2.0f), col, text);
	};

	auto centeredTop = [&](const char* text, float cx, float top_y, ImU32 col)
	{
		ImVec2 tsz = small_font->CalcTextSizeA(sfs, FLT_MAX, 0.0f, text);
		dl->AddText(small_font, sfs, ImVec2(svg_x + cx - tsz.x * 0.5f, svg_y + top_y), col, text);
	};

	auto previewColor = [&](const float* color, const bool rainbow) -> ImRGBA
	{
		if (rainbow)
			return ImRGBA(color_red, color_green, color_blue, alpha);
		return ImRGBA(color[0], color[1], color[2], alpha);
	};

	const Sakura::Preview3D::PreviewOverlay& overlay = Sakura::Preview3D::GetOverlay();
	if (hasPreviewTexture && overlay.valid && visualstab == 0)
	{
		const float bx = overlay.boxX;
		const float by = overlay.boxY;
		const float bw = overlay.boxW;
		const float bh = overlay.boxH;
		const float bcx = bx + bw * 0.5f;
		const ImRGBA previewBoxColor = previewColor(cvar.visual_box_color_tt, cvar.rainbow_box_tt != 0);

		if (cvar.visual_box)
		{
			const ImVec2 boxPos = S(bx, by);
			Sakura::Esp::Player::DrawBox(boxPos.x, boxPos.y, bw, bh, previewBoxColor);
		}
		if (cvar.visual_health)
		{
			const float barLeft = bx - 8.0f;
			const float barRight = bx - 4.0f;
			dl->AddRectFilled(S(barLeft - 1.0f, by - 1.0f), S(barRight + 1.0f, by + bh + 1.0f), ImColor(0.0f, 0.0f, 0.0f, alpha));
			dl->AddRectFilled(S(barLeft, by), S(barRight, by + bh), ImColor(0.08f, 0.07f, 0.10f, alpha));
			dl->AddRectFilled(S(barLeft, by), S(barRight, by + bh), ImColor(0.35f, 0.95f, 0.45f, alpha));
		}
		if (cvar.visual_reload_bar)
			dl->AddRectFilled(S(bx + bw + 5.0f, by), S(bx + bw + 10.0f, by + bh), reload_col, 0.0f);
		if (cvar.skeleton_player_bone)
		{
			const ImRGBA color = previewColor(cvar.skeleton_player_bone_color_tt, cvar.rainbow_skeleton_tt != 0);
			const ImU32 col = ImGui::GetColorU32(ImVec4(color.r, color.g, color.b, color.a));
			for (const Sakura::Preview3D::PreviewLine& line : overlay.skeleton)
				dl->AddLine(S(line.x0, line.y0), S(line.x1, line.y1), col, 2.0f);
		}
		if (cvar.skeleton_player_hitbox)
		{
			const ImRGBA color = previewColor(cvar.skeleton_player_hitbox_color_tt, false);
			const ImU32 col = ImGui::GetColorU32(ImVec4(color.r, color.g, color.b, color.a));
			for (const Sakura::Preview3D::PreviewLine& line : overlay.hitboxes)
				dl->AddLine(S(line.x0, line.y0), S(line.x1, line.y1), col, 1.5f);
		}
		if (cvar.visual_lines)
		{
			const ImRGBA color = previewColor(cvar.visual_lines_color_tt, cvar.rainbow_snaplines_tt != 0);
			dl->AddLine(S(110.0f, 350.0f), S(overlay.originX, overlay.originY), ImGui::GetColorU32(ImVec4(color.r, color.g, color.b, color.a)), 2.0f);
		}
		if (cvar.visual_line_of_sight)
			dl->AddLine(S(bcx, by + bh * 0.12f), S(215.0f, by + bh * 0.02f), los_col, 2.0f);
		if (cvar.visual_bullet_trace)
		{
			const float traceY = by + bh * 0.42f;
			ImVec2 a = S(bx + bw * 0.62f, traceY), b = S(215.0f, by + bh * 0.52f);
			ImVec2 d(b.x - a.x, b.y - a.y);
			const float len = sqrtf(d.x * d.x + d.y * d.y);
			if (len > 0.0f)
			{
				d.x /= len; d.y /= len;
				const ImU32 traceColor = ImGui::GetColorU32(ImVec4(previewBoxColor.r, previewBoxColor.g, previewBoxColor.b, previewBoxColor.a));
				for (float t = 0.0f; t < len; t += 10.0f)
				{
					const float e = ImMin(t + 6.0f, len);
					dl->AddLine(ImVec2(a.x + d.x * t, a.y + d.y * t), ImVec2(a.x + d.x * e, a.y + d.y * e), traceColor, 2.0f);
				}
			}
		}

		if (cvar.visual_name) centered("EvilScream", bcx, by - 10.0f, white);
		if (cvar.visual_vip) centered("VIP", bcx, by - (cvar.visual_name ? 26.0f : 10.0f), white);
		if (cvar.visual_weapon) centered("AK-47", bcx, by + bh + 14.0f, white);
		if (cvar.visual_model)
		{
			const char* modelText = overlay.modelName.empty() ? "leet" : overlay.modelName.c_str();
			centered(modelText, bcx, by + bh + (cvar.visual_weapon ? 27.0f : 14.0f), white);
		}
	}
	else if (hasPreviewTexture && overlay.valid && visualstab == 2)
	{
		const float bx = overlay.boxX;
		const float by = overlay.boxY;
		const float bw = overlay.boxW;
		const float bh = overlay.boxH;
		const float bcx = bx + bw * 0.5f;

		if (cvar.visual_box_world)
		{
			const ImVec2 boxPos = S(bx, by);
			Sakura::Esp::World::DrawBox(boxPos.x, boxPos.y, bw, bh);
		}
		if (cvar.skeleton_world_bone)
		{
			const ImRGBA color = previewColor(cvar.skeleton_world_bone_color, cvar.rainbow_world_bone != 0);
			const ImU32 col = ImGui::GetColorU32(ImVec4(color.r, color.g, color.b, color.a));
			for (const Sakura::Preview3D::PreviewLine& line : overlay.skeleton)
				dl->AddLine(S(line.x0, line.y0), S(line.x1, line.y1), col, 2.0f);
		}
		if (cvar.skeleton_world_hitbox)
		{
			const ImRGBA color = previewColor(cvar.skeleton_world_hitbox_color, cvar.rainbow_world_hitbox != 0);
			const ImU32 col = ImGui::GetColorU32(ImVec4(color.r, color.g, color.b, color.a));
			for (const Sakura::Preview3D::PreviewLine& line : overlay.hitboxes)
				dl->AddLine(S(line.x0, line.y0), S(line.x1, line.y1), col, 1.5f);
		}
		if (cvar.visual_model_world)
		{
			const char* fullName = overlay.modelName.empty() ? "w_ak47" : overlay.modelName.c_str();
			const char* label = (strlen(fullName) > 2) ? fullName + 2 : fullName;
			centeredTop(label, bcx, by - 16.0f, white);
		}
		if (cvar.visual_name_world)
			centeredTop("EvilScream", bcx, by + bh, ImGui::GetColorU32(ImVec4(1.0f, 0.0f, 0.0f, alpha)));
	}
	else if (!hasPreviewTexture)
	{
		if (cvar.visual_box)
			dl->AddRect(S(53, 42), S(167, 342), box_col, 0.0f, 0, 2.0f);
		if (cvar.visual_health)
		{
			dl->AddRectFilled(S(43, 42), S(48, 342), ImGui::GetColorU32(ImVec4(0.204f, 0.165f, 0.231f, alpha)), 0.0f);
			dl->AddRectFilled(S(43, 114), S(48, 342), health_col, 0.0f);
		}
		if (cvar.visual_reload_bar)
			dl->AddRectFilled(S(172, 42), S(177, 342), reload_col, 0.0f);
		if (cvar.skeleton_player_bone)
		{
			dl->AddLine(S(110, 75), S(110, 200), skeleton_col, 2.0f);
			dl->AddLine(S(77, 120), S(143, 120), skeleton_col, 2.0f);
			dl->AddLine(S(77, 120), S(71, 195), skeleton_col, 2.0f);
			dl->AddLine(S(143, 120), S(149, 195), skeleton_col, 2.0f);
			dl->AddLine(S(110, 200), S(93, 335), skeleton_col, 2.0f);
			dl->AddLine(S(110, 200), S(127, 335), skeleton_col, 2.0f);
		}
		if (cvar.skeleton_player_hitbox)
		{
			dl->AddCircle(S(110, 75), 27.0f, hitbox_col, 32, 2.0f);
			dl->AddRect(S(83, 106), S(137, 196), hitbox_col, 0.0f, 0, 2.0f);
		}
		if (cvar.visual_lines)
			dl->AddLine(S(110, 370), S(110, 344), snapline_col, 2.0f);
		if (cvar.visual_line_of_sight)
			dl->AddLine(S(110, 75), S(210, 55), los_col, 2.0f);
		if (cvar.visual_bullet_trace)
		{
			ImVec2 a = S(135, 165), b = S(215, 200);
			ImVec2 d(b.x - a.x, b.y - a.y);
			float len = sqrtf(d.x * d.x + d.y * d.y);
			if (len > 0.0f)
			{
				d.x /= len; d.y /= len;
				for (float t = 0.0f; t < len; t += 10.0f)
				{
					float e = ImMin(t + 6.0f, len);
					dl->AddLine(ImVec2(a.x + d.x * t, a.y + d.y * t), ImVec2(a.x + d.x * e, a.y + d.y * e), trace_col, 2.0f);
				}
			}
		}

		if (cvar.visual_name) centered("EvilScream", 110.0f, 32.0f, white);
		if (cvar.visual_vip) centered("VIP", 110.0f, 16.0f, white);
		if (cvar.visual_weapon) centered("AK-47", 110.0f, 356.0f, white);
		if (cvar.visual_model) centered("leet", 110.0f, 369.0f, white);
	}

	dl->PopClipRect();
}

// ---------------------------------------------------------------------------
// Target panel (Rage / Legit aimbot target picker + FOV visualisation)
// ---------------------------------------------------------------------------

struct TargetSpot
{
	const char* name;
	int hitbox_index;
	float x;
	float y;
	float r;
};

static const TargetSpot kTargetSpots[] = {
	{ "Head", 11, 110.0f, 62.0f, 17.0f },
	{ "Neck", 10, 110.0f, 92.0f, 9.0f },
	{ "Upper chest", 9, 110.0f, 128.0f, 20.0f },
	{ "Lower chest", 8, 110.0f, 166.0f, 20.0f },
	{ "Stomach", 7, 110.0f, 204.0f, 18.0f },
};

static void DrawDashedCircle(ImDrawList* dl, const ImVec2 center, const float radius, const ImU32 col, const float thickness, const int dashes)
{
	if (radius <= 0.5f || dashes <= 0)
		return;

	const float tau = 6.2831853f;

	for (int i = 0; i < dashes; ++i)
	{
		const float start = tau * (float)i / (float)dashes;
		const float end = start + (tau / (float)dashes) * 0.55f;
		dl->PathArcTo(center, radius, start, end, 8);
		dl->PathStroke(col, 0, thickness);
	}
}

static void DrawTargetPanel(const ImVec2 root_pos, const float x, const float y, const float w, const float h,
	float* hitbox, const float* fov, const bool rage)
{
	const float alpha = Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImVec2 pmin(root_pos.x + x, root_pos.y + y);
	const ImVec2 pmax(pmin.x + w, pmin.y + h);

	ImFont* bold = RowFont();
	ImFont* small_font = SmallFont();
	const float bfs = bold->FontSize;
	const float sfs = small_font->FontSize;

	// The body picker only offers the five torso/head spots; migrate legacy
	// arm/leg hitbox indices to Head so the selection always has a visible spot.
	int selected_spot = 0;

	if (hitbox)
	{
		const int current = (int)(*hitbox + 0.5f);
		int found = -1;

		for (int i = 0; i < 5; ++i)
		{
			if (kTargetSpots[i].hitbox_index == current)
			{
				found = i;
				break;
			}
		}

		if (found < 0)
		{
			*hitbox = (float)kTargetSpots[0].hitbox_index;
			found = 0;
		}

		selected_spot = found;
	}

	// Smoothly transition the target highlight and FOV visualisation.
	static const float* anim_hitbox = nullptr;
	static const float* anim_fov = nullptr;
	static float ring_x = 110.0f;
	static float ring_y = 62.0f;
	static float ring_fov = 0.0f;
	static float cone_fov = 0.0f;
	static float select_pulse = 0.0f;

	if (hitbox != anim_hitbox || fov != anim_fov)
	{
		anim_hitbox = hitbox;
		anim_fov = fov;
		const TargetSpot& s = kTargetSpots[selected_spot];
		ring_x = s.x;
		ring_y = s.y;
		ring_fov = fov ? ImClamp(*fov, 0.0f, 180.0f) : 0.0f;
		cone_fov = fov ? ImClamp(*fov, 0.0f, 180.0f) : 0.0f;
		select_pulse = 0.0f;
	}

	const TargetSpot& selected = kTargetSpots[selected_spot];
	ring_x = AnimApproach(ring_x, selected.x, 18.0f);
	ring_y = AnimApproach(ring_y, selected.y, 18.0f);
	if (fov)
	{
		float target_fov = *fov;
		if (target_fov < 0.0f)
			target_fov = 0.0f;
		if (target_fov > 180.0f)
			target_fov = 180.0f;
		ring_fov = AnimApproach(ring_fov, target_fov, 20.0f);
		cone_fov = AnimApproach(cone_fov, target_fov, 20.0f);
	}
	if (select_pulse > 0.0f)
	{
		select_pulse -= ImGui::GetIO().DeltaTime * 4.5f;
		if (select_pulse < 0.0f)
			select_pulse = 0.0f;
	}

	// Canvas placement
	const char* caption = "Click a spot to aim there";
	const ImVec2 caption_sz = small_font->CalcTextSizeA(sfs, FLT_MAX, 0.0f, caption);
	const float margin_top = 38.0f;
	const float margin_bottom = caption_sz.y + 20.0f;
	const float avail_h = ImMax(40.0f, h - margin_top - margin_bottom);
	const float avail_w = ImMax(40.0f, w - 24.0f);
	float scale = ImMin(avail_w / 220.0f, avail_h / 390.0f);

	if (scale <= 0.01f)
		scale = 0.01f;

	const float draw_h = 390.0f * scale;
	const float svg_x = pmin.x + (w - 220.0f * scale) * 0.5f;
	const float svg_y = pmin.y + margin_top + ImMax(0.0f, (avail_h - draw_h) * 0.5f);
	auto S = [&](const float sx, const float sy) { return ImVec2(svg_x + sx * scale, svg_y + sy * scale); };

	// Hotspots first so the header highlights a new pick on the same frame.
	int hovered_spot = -1;

	for (int i = 0; i < 5; ++i)
	{
		const TargetSpot& spot = kTargetSpots[i];
		const float vr = ImMax(spot.r * scale, 7.5f);
		const float hit_r = ImMax(vr, 11.0f);
		const ImVec2 c = S(spot.x, spot.y);

		ImGui::PushID(2000 + i);
		ImGui::SetCursorPos(ImVec2(c.x - root_pos.x - hit_r, c.y - root_pos.y - hit_r));
		ImGui::InvisibleButton("##target_spot", ImVec2(hit_r * 2.0f, hit_r * 2.0f));

		const ImVec2 mouse = ImGui::GetIO().MousePos;
		const float dx = mouse.x - c.x;
		const float dy = mouse.y - c.y;
		const bool in_circle = (dx * dx + dy * dy) <= hit_r * hit_r;

		if (in_circle && ImGui::IsItemHovered())
		{
			hovered_spot = i;
			ImGui::SetTooltip("%s", spot.name);

			if (hitbox && ImGui::IsItemClicked())
			{
				*hitbox = (float)spot.hitbox_index;
				selected_spot = i;
				select_pulse = 1.0f;
			}
		}

		ImGui::PopID();
	}

	dl->AddRectFilled(pmin, pmax, ImGui::GetColorU32(ImVec4(0.125f, 0.098f, 0.149f, alpha)), 12.0f);
	dl->PushClipRect(pmin, pmax, true);

	// header
	dl->AddText(bold, bfs, ImVec2(pmin.x + 14.0f, pmin.y + 12.0f), Ui::TextColor(alpha), "Target");
	const ImVec2 header_title_sz = bold->CalcTextSizeA(bfs, FLT_MAX, 0.0f, "Target");
	if (fov)
	{
		char fov_buf[32];
		snprintf(fov_buf, sizeof(fov_buf), "FOV %.0f%s", *fov, u8"\u00B0");
		dl->AddText(small_font, sfs, ImVec2(pmin.x + 14.0f + header_title_sz.x + 10.0f, pmin.y + 12.0f + (bfs - sfs) * 0.5f), Ui::MutedColor(alpha), fov_buf);
	}

	const char* selected_name = kTargetSpots[selected_spot].name;
	const ImVec2 name_sz = small_font->CalcTextSizeA(sfs, FLT_MAX, 0.0f, selected_name);
	dl->AddText(small_font, sfs, ImVec2(pmax.x - 14.0f - name_sz.x, pmin.y + 12.0f + (bfs - sfs) * 0.5f), Ui::AccentColor(alpha), selected_name);

	// silhouette
	const ImU32 body_col = ImGui::GetColorU32(ImVec4(0.290f, 0.239f, 0.322f, alpha));
	dl->AddCircleFilled(S(110.0f, 62.0f), 24.0f * scale, body_col, 32);
	{
		const ImVec2 torso[] = { S(77, 91), S(143, 91), S(131, 211), S(89, 211) };
		const ImVec2 rArm[] = { S(143, 91), S(157, 191), S(135, 191), S(131, 141) };
		const ImVec2 lArm[] = { S(77, 91), S(63, 191), S(85, 191), S(89, 141) };
		const ImVec2 rLeg[] = { S(110, 231), S(131, 211), S(137, 286), S(113, 286) };
		const ImVec2 lLeg[] = { S(110, 231), S(89, 211), S(83, 286), S(107, 286) };
		dl->AddConvexPolyFilled(torso, 4, body_col);
		dl->AddConvexPolyFilled(rArm, 4, body_col);
		dl->AddConvexPolyFilled(lArm, 4, body_col);
		dl->AddConvexPolyFilled(rLeg, 4, body_col);
		dl->AddConvexPolyFilled(lLeg, 4, body_col);
	}

	// FOV: top-down cone for Rage (half-angle in degrees), ring for Legit Aimbot.
	if (fov)
	{
		if (rage)
		{
			const float angle = cone_fov;

			if (angle > 0.5f)
			{
				const float a = angle * 3.14159265f / 180.0f;
				const ImVec2 apex = S(110.0f, 340.0f);
				const float radius = 56.0f * scale;
				const ImU32 fill_col = Ui::AccentColor(0.22f * alpha);
				const ImU32 line_col = Ui::AccentColor(0.9f * alpha);
				const float a0 = -1.5707963f - a;
				const float a1 = -1.5707963f + a;
				const int segs = 36;
				ImVec2 prev(apex.x + cosf(a0) * radius, apex.y + sinf(a0) * radius);

				for (int k = 1; k <= segs; ++k)
				{
					const float ang = a0 + (a1 - a0) * (float)k / (float)segs;
					const ImVec2 cur(apex.x + cosf(ang) * radius, apex.y + sinf(ang) * radius);
					dl->AddTriangleFilled(apex, prev, cur, fill_col);
					prev = cur;
				}

				if (a < 3.14159265f - 0.01f)
				{
					dl->AddLine(apex, ImVec2(apex.x + cosf(a0) * radius, apex.y + sinf(a0) * radius), line_col, 1.5f);
					dl->AddLine(apex, ImVec2(apex.x + cosf(a1) * radius, apex.y + sinf(a1) * radius), line_col, 1.5f);
				}

				dl->PathArcTo(apex, radius, a0, a1, segs);
				dl->PathStroke(line_col, 0, 1.5f);
			}
		}
		else
		{
			const float ring_r = (20.0f + ring_fov) * scale;
			DrawDashedCircle(dl, S(ring_x, ring_y), ring_r,
				ImGui::GetColorU32(ImVec4(0.95f, 0.92f, 0.94f, 0.9f * alpha)), 1.5f, 18);
		}
	}

	// clickable spots
	for (int i = 0; i < 5; ++i)
	{
		const TargetSpot& spot = kTargetSpots[i];
		const ImVec2 c = S(spot.x, spot.y);
		const float r = ImMax(spot.r * scale, 7.5f);

		if (i == selected_spot)
		{
			if (select_pulse > 0.01f)
			{
				const float pulse_r = r + (1.0f - select_pulse) * 9.0f;
				dl->AddCircle(c, pulse_r, Ui::AccentColor(0.40f * select_pulse * alpha), 24, 1.5f);
			}
			dl->AddCircleFilled(c, r, Ui::AccentColor(0.95f * alpha), 24);
			dl->AddCircle(c, r + 2.0f, Ui::AccentColor(0.35f * alpha), 24, 1.0f);
		}
		else if (i == hovered_spot)
		{
			dl->AddCircleFilled(c, r, Ui::AccentColor(0.18f * alpha), 24);
			dl->AddCircle(c, r, Ui::AccentColor(alpha), 24, 1.5f);
		}
		else
		{
			DrawDashedCircle(dl, c, r, Ui::AccentColor(0.85f * alpha), 1.2f, 14);
		}
	}

	dl->AddText(small_font, sfs, ImVec2(pmin.x + (w - caption_sz.x) * 0.5f, pmax.y - caption_sz.y - 10.0f),
		Ui::MutedColor(alpha), caption);

	dl->PopClipRect();
}

// ---------------------------------------------------------------------------
// Menu window
// ---------------------------------------------------------------------------

struct PillRow
{
	std::vector<std::string> labels;
	int current = 0;
	int kind = 0; // 0 visual sub, 1 color sub, 2 legit group, 3 legit weapon
};

static void DrawTitleFlower(ImDrawList* dl, float cx, float cy, float radius, ImU32 col, float rotation, float scale)
{
	float r = radius * scale;
	for (int k = 0; k < 5; ++k)
	{
		float ang = -1.5707963f + rotation + k * 6.2831853f / 5.0f;
		ImVec2 c(cx + cosf(ang) * r * 0.55f, cy + sinf(ang) * r * 0.55f);
		dl->AddCircleFilled(c, r * 0.44f, col, 16);
	}
	dl->AddCircleFilled(ImVec2(cx, cy), r * 0.34f, col, 12);
}

void DrawMenuWindow()
{
	static float alpha = 0.f;

	static bool prev_show = false;
	if (bShowMenu)
	{
		alpha = AnimApproach(alpha, 1.0f, 16.0f);
		if (1.0f - alpha < 0.002f) alpha = 1.0f;
	}
	else
	{
		alpha = AnimApproach(alpha, 0.0f, 18.0f);
		if (alpha < 0.002f) alpha = 0.0f;
	}
	Sakura::Menu::currentAlphaFade = (int)(alpha * 255.0f);
	if (!bShowMenu && alpha == 0)
	{
		prev_show = false;
		return;
	}
	bool just_opened = bShowMenu && !prev_show;
	prev_show = bShowMenu;

	// raining effect
	ImGui::SetNextWindowSize({ ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y });
	ImGui::SetNextWindowPos({ 0, 0 });
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, cvar.visual_menu_bg_opacity + alpha - 0.77f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
	ImGui::Begin(/*##bgmenu*/"##bgmenu", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs);
	{
		if (cvar.visual_menu_raining)
			DrawMenuWeather(ImGui::GetWindowDrawList(), ImGui::GetWindowPos(), alpha);
	}
	ImGui::End();
	ImGui::PopStyleVar(2);
	
	const float menu_w = 900.0f;
	const float menu_h = 580.0f;
	ImVec2 display = ImGui::GetIO().DisplaySize;
	const float open_ease = EaseOutCubic(alpha);
	float mx = (display.x - menu_w) * 0.5f;
	float my = (display.y - menu_h) * 0.5f + (1.0f - open_ease) * 14.0f;
	if (mx < 0.0f) mx = 0.0f;
	if (my < 0.0f) my = 0.0f;

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
	ImGui::SetNextWindowPos(ImVec2(mx, my), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(menu_w, menu_h), ImGuiCond_Always);
	ImGui::Begin("##menu", nullptr,
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
		ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings);
	{
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImVec2 root_pos = ImGui::GetWindowPos();
		auto P = [&](float x, float y) { return ImVec2(root_pos.x + x, root_pos.y + y); };
		const float a = alpha;

		// app background and static chrome
		dl->AddRectFilled(P(0, 0), P(menu_w, menu_h), UiColor(cvar.visual_menu_color_items, a), 14.0f);
		dl->AddRectFilled(P(0, 0), P(menu_w, 56.0f), UiColor(cvar.visual_menu_color_header, a), 14.0f, ImDrawFlags_RoundCornersTop);
		dl->AddRectFilled(P(0, 549.0f), P(menu_w, menu_h), UiColor(cvar.visual_menu_color_footer, a), 14.0f, ImDrawFlags_RoundCornersBottom);
		dl->AddLine(P(0, 56.5f), P(menu_w, 56.5f), Ui::BorderColor(a), 1.0f);
		dl->AddLine(P(135.5f, 57.0f), P(135.5f, 549.0f), Ui::BorderColor(a), 1.0f);
		dl->AddLine(P(136.0f, 101.5f), P(menu_w, 101.5f), Ui::BorderColor(a), 1.0f);
		dl->AddLine(P(0, 549.5f), P(menu_w, 549.5f), Ui::BorderColor(a), 1.0f);

		// header logo + title
		DrawTitleFlower(dl, root_pos.x + 24.5f, root_pos.y + 28.0f, 8.0f, UiColor(cvar.visual_menu_color_logo, a), (1.0f - open_ease) * 1.5f, 0.82f + 0.18f * open_ease);
		ImFont* title_font = Sakura::Menu::Fonts::titleCheatFont ? Sakura::Menu::Fonts::titleCheatFont : RowFont();
		float title_fs = title_font->FontSize;
		ImVec2 title_sz = title_font->CalcTextSizeA(title_fs, FLT_MAX, 0.0f, "Sakura");
		dl->AddText(title_font, title_fs, ImVec2(root_pos.x + 41.0f, root_pos.y + 28.0f - title_sz.y * 0.5f), Ui::TextColor(a), "Sakura");

		// footer: real menu key chip + version
		ImFont* small_font = SmallFont();
		float small_fs = small_font->FontSize;
		const ImU32 footer_text_col = UiColor(cvar.visual_menu_color_footer_text, a);
		const char* key_name = (cvar.gui_key < 0.0f || cvar.gui_key > 254.0f) ? "Insert" : KeyEventChar((int)cvar.gui_key);
		if (!key_name || !key_name[0])
			key_name = "Insert";
		const ImVec2 key_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, key_name);
		const float footer_cy = 550.0f + 15.0f;
		const float key_pad_x = 7.0f;
		const float key_h = 20.0f;
		const ImVec2 key_min(root_pos.x + 16.0f, root_pos.y + footer_cy - key_h * 0.5f);
		const ImVec2 key_max(key_min.x + key_sz.x + key_pad_x * 2.0f, key_min.y + key_h);
		dl->AddRectFilled(key_min, key_max, UiColor(cvar.visual_menu_color_widgets, a), 5.0f);
		dl->AddRect(key_min, key_max, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.10f * a)), 5.0f, 0, 1.0f);
		dl->AddText(small_font, small_fs, ImVec2(key_min.x + key_pad_x, root_pos.y + footer_cy - key_sz.y * 0.5f), Ui::TextColor(a), key_name);
		const char* foot_l = "to hide menu";
		ImVec2 fl_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, foot_l);
		dl->AddText(small_font, small_fs, ImVec2(key_max.x + 7.0f, root_pos.y + footer_cy - fl_sz.y * 0.5f), footer_text_col, foot_l);
		const char* foot_r = "v1.104, Counter-Strike 1.6";
		ImVec2 fr_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, foot_r);
		const char* unload_label = "Unload";
		const ImVec2 unload_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, unload_label);
		const float unload_w = unload_sz.x + 18.0f;
		const float unload_h = 20.0f;
		const float version_x = root_pos.x + menu_w - 16.0f - fr_sz.x;
		const ImVec2 unload_min(version_x - 12.0f - unload_w, root_pos.y + footer_cy - unload_h * 0.5f);
		ImGui::PushID("footer_unload");
		ImGui::SetCursorScreenPos(unload_min);
		const bool unload_clicked = ImGui::InvisibleButton("##footer_unload_btn", ImVec2(unload_w, unload_h));
		const bool unload_hovered = ImGui::IsItemHovered();
		ImGui::PopID();
		if (unload_clicked)
			Sakura::Unloading = true;
		const ImVec2 unload_max(unload_min.x + unload_w, unload_min.y + unload_h);
		dl->AddRectFilled(unload_min, unload_max, ImGui::GetColorU32(ImVec4(1.0f, 0.35f, 0.35f, (unload_hovered ? 0.22f : 0.10f) * a)), 5.0f);
		dl->AddRect(unload_min, unload_max, ImGui::GetColorU32(ImVec4(1.0f, 0.48f, 0.48f, (unload_hovered ? 0.85f : 0.55f) * a)), 5.0f, 0, 1.0f);
		dl->AddText(small_font, small_fs, ImVec2(unload_min.x + (unload_w - unload_sz.x) * 0.5f, root_pos.y + footer_cy - unload_sz.y * 0.5f), ImGui::GetColorU32(ImVec4(1.0f, 0.62f, 0.62f, a)), unload_label);
		dl->AddText(small_font, small_fs, ImVec2(version_x, root_pos.y + footer_cy - fr_sz.y * 0.5f), footer_text_col, foot_r);

		// header search
		static float search_focus_anim = 0.0f;
		ImVec4 frame_base = UiColorVec(cvar.visual_menu_color_widgets, a);
		ImVec4 frame_hot = ImLerp(frame_base, ImVec4(1.0f, 1.0f, 1.0f, a), 0.06f);
		frame_hot.w = a;
		ImVec4 border_base(0.204f, 0.165f, 0.231f, a);
		ImVec4 border_accent = (ImVec4)Sakura::Menu::GetMenuColor(a);
		border_accent.w = a;
		ImVec4 border_col = ImLerp(border_base, border_accent, search_focus_anim);
		ImGui::SetCursorPos(ImVec2(608.0f, 13.0f));
		ImGui::PushFont(RowFont());
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 7));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, frame_base);
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, frame_hot);
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, frame_hot);
		ImGui::PushStyleColor(ImGuiCol_Border, ImGui::GetColorU32(border_col));
		ImGui::PushStyleColor(ImGuiCol_Text, Ui::TextColor(a));
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, Ui::MutedColor(a));
		ImGui::SetNextItemWidth(276.0f);
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F))
			ImGui::SetKeyboardFocusHere();
		ImGui::InputTextWithHint("##search", "Search settings", g_search, sizeof(g_search));
		bool search_focused = ImGui::IsItemActive();
		ImGui::PopStyleColor(6);
		ImGui::PopStyleVar(3);
		ImGui::PopFont();
		search_focus_anim = AnimApproach(search_focus_anim, search_focused ? 1.0f : 0.0f, 16.0f);

		// section nav
		std::vector<std::string> sections = { "Rage", "Legit", "Visuals", "Misc", "Sakura", "Lua", "Server" };
		static float nav_ind_y = -1.0f;
		static float nav_sel_anim[7] = { 0, 0, 0, 0, 0, 0, 0 };
		static float nav_hover_anim[7] = { 0, 0, 0, 0, 0, 0, 0 };
		float nav_target_y = 69.0f + tab * 43.0f;
		if (nav_ind_y < 0.0f) nav_ind_y = nav_target_y;
		nav_ind_y = AnimApproach(nav_ind_y, nav_target_y, 18.0f);
		dl->AddRectFilled(P(12.0f, nav_ind_y), P(123.0f, nav_ind_y + 39.0f), Ui::AccentColor(a), 8.0f);
		for (int i = 0; i < (int)sections.size(); ++i)
		{
			float bx = 12.0f, by = 69.0f + i * 43.0f, bw = 111.0f, bh = 39.0f;
			ImGui::PushID(i);
			ImGui::SetCursorPos(ImVec2(bx, by));
			bool clicked = ImGui::InvisibleButton("##nav", ImVec2(bw, bh));
			bool hovered = ImGui::IsItemHovered();
			bool selected = (tab == i);
			nav_sel_anim[i] = AnimApproach(nav_sel_anim[i], selected ? 1.0f : 0.0f, 20.0f);
			nav_hover_anim[i] = AnimApproach(nav_hover_anim[i], (hovered && !selected) ? 1.0f : 0.0f, 16.0f);
			if (nav_hover_anim[i] > 0.001f)
				dl->AddRectFilled(P(bx, by), P(bx + bw, by + bh), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.045f * nav_hover_anim[i] * a)), 8.0f);
			ImVec4 muted_v(0.659f, 0.596f, 0.651f, a);
			ImVec4 text_v(0.953f, 0.918f, 0.941f, a);
			ImVec4 dark_v(0.09f, 0.07f, 0.10f, a);
			ImVec4 col_v = ImLerp(muted_v, text_v, nav_hover_anim[i]);
			col_v = ImLerp(col_v, dark_v, nav_sel_anim[i]);
			ImFont* nf = RowFont();
			float nfs = nf->FontSize;
			ImVec2 nsz = nf->CalcTextSizeA(nfs, FLT_MAX, 0.0f, sections[i].c_str());
			dl->AddText(nf, nfs, P(bx + 12.0f, by + (bh - nsz.y) * 0.5f), ImGui::GetColorU32(col_v), sections[i].c_str());
			ImGui::PopID();
			if (clicked)
			{
				tab = i;
				ragebottab = 0;
				legitbottab = 0;
				visualstab = 0;
				g_visual_sub = 0;
				misctab = 0;
				sakuratab = 0;
				luatab = 0;
				servertab = 0;
				g_search[0] = 0;
			}
		}

		// right top tabs
		{
			std::vector<std::string> pages = PageLabels(tab);
			int cur = CurrentPageIndex();
			if (cur < 0 || cur >= (int)pages.size())
			{
				cur = 0;
				SetCurrentPageIndex(0);
			}
			struct TabGeom { float x; float w; ImVec2 sz; };
			std::vector<TabGeom> geoms;
			geoms.reserve(pages.size());
			float tx = 156.0f;
			ImFont* tf = RowFont();
			float tfs = tf->FontSize;
			for (int i = 0; i < (int)pages.size(); ++i)
			{
				ImVec2 tsz = tf->CalcTextSizeA(tfs, FLT_MAX, 0.0f, pages[i].c_str());
				geoms.push_back({ tx, tsz.x, tsz });
				tx += tsz.x + 22.0f;
			}
			static int tab_anim_section = -1;
			static float tab_sel_anim[24] = {};
			static float tab_hover_anim[24] = {};
			static float tab_ind_x = 156.0f;
			static float tab_ind_w = 40.0f;
			static bool tab_ind_init = false;
			if (tab_anim_section != tab)
			{
				tab_anim_section = tab;
				for (int i = 0; i < 24; ++i) { tab_sel_anim[i] = 0.0f; tab_hover_anim[i] = 0.0f; }
				tab_ind_init = false;
			}
			float target_x = (cur < (int)geoms.size()) ? geoms[cur].x : 156.0f;
			float target_w = (cur < (int)geoms.size()) ? geoms[cur].w : 0.0f;
			if (!tab_ind_init)
			{
				tab_ind_x = target_x;
				tab_ind_w = target_w;
				tab_ind_init = true;
			}
			else
			{
				tab_ind_x = AnimApproach(tab_ind_x, target_x, 18.0f);
				tab_ind_w = AnimApproach(tab_ind_w, target_w, 18.0f);
			}
			ImVec4 muted_v(0.659f, 0.596f, 0.651f, a);
			ImVec4 text_v(0.953f, 0.918f, 0.941f, a);
			for (int i = 0; i < (int)pages.size(); ++i)
			{
				const TabGeom& g = geoms[i];
				ImGui::PushID(i);
				ImGui::SetCursorPos(ImVec2(g.x, 57.0f));
				bool clicked = ImGui::InvisibleButton("##tab", ImVec2(g.w, 44.0f));
				bool hovered = ImGui::IsItemHovered();
				bool selected = (i == cur);
				tab_sel_anim[i] = AnimApproach(tab_sel_anim[i], selected ? 1.0f : 0.0f, 20.0f);
				tab_hover_anim[i] = AnimApproach(tab_hover_anim[i], (hovered && !selected) ? 1.0f : 0.0f, 16.0f);
				ImVec4 col_v = ImLerp(muted_v, text_v, tab_sel_anim[i]);
				col_v = ImLerp(col_v, ImVec4(1, 1, 1, a), 0.35f * tab_hover_anim[i]);
				if (tab_sel_anim[i] > 0.001f)
					dl->AddRectFilled(P(g.x - 10.0f, 62.0f), P(g.x + g.w + 10.0f, 96.0f), UiColor(cvar.visual_menu_color_tab_selected, a * tab_sel_anim[i]), 8.0f);
				dl->AddText(tf, tfs, P(g.x, 57.0f + (42.0f - g.sz.y) * 0.5f), ImGui::GetColorU32(col_v), pages[i].c_str());
				ImGui::PopID();
				if (clicked)
				{
					SetCurrentPageIndex(i);
					g_search[0] = 0;
				}
			}
			dl->AddRectFilled(P(tab_ind_x, 99.0f), P(tab_ind_x + tab_ind_w, 101.0f), Ui::AccentColor(a));
		}

		bool search_mode = (g_search[0] != 0);
		std::vector<PillRow> pill_rows;
		if (!search_mode)
		{
			if (tab == 2 && visualstab <= 2)
			{
				PillRow pr;
				pr.labels = SubTabLabelsFor(2, visualstab);
				pr.current = g_visual_sub;
				if (pr.current < 0 || pr.current >= (int)pr.labels.size()) pr.current = 0;
				pr.kind = 0;
				pill_rows.push_back(std::move(pr));
			}
			else if (tab == 1 && legitbottab != 4)
			{
				CheckSubSection(cvar.menu_legit_global_section, cvar.menu_legit_sub_section);
				int group = (int)cvar.menu_legit_global_section;
				if (group < 0 || group > 5) group = 0;
				PillRow gr;
				gr.labels = WeaponGroupLabels();
				gr.current = group;
				gr.kind = 2;
				pill_rows.push_back(std::move(gr));

				PillRow wr;
				wr.labels = WeaponLabels(group);
				int wp = (int)cvar.menu_legit_sub_section;
				if (wp < 0 || wp >= (int)wr.labels.size()) wp = 0;
				wr.current = wp;
				wr.kind = 3;
				pill_rows.push_back(std::move(wr));
			}

			static std::map<std::string, float> pill_sel_anim;
			static std::map<std::string, float> pill_hov_anim;
			ImFont* pf = SmallFont();
			float pfs = pf->FontSize;
			ImVec4 muted_v(0.659f, 0.596f, 0.651f, a);
			ImVec4 text_v(0.953f, 0.918f, 0.941f, a);
			ImVec4 white_v(1.0f, 1.0f, 1.0f, a);
			for (int r = 0; r < (int)pill_rows.size(); ++r)
			{
				PillRow& pr = pill_rows[r];
				float bx = 156.0f;
				float by = 102.0f + r * 35.0f + 10.0f;
				for (int i = 0; i < (int)pr.labels.size(); ++i)
				{
					std::string key = std::to_string(pr.kind) + "|" + pr.labels[i];
					ImVec2 psz = pf->CalcTextSizeA(pfs, FLT_MAX, 0.0f, pr.labels[i].c_str());
					float pw = psz.x + 24.0f;
					float ph = 25.0f;
					ImGui::PushID(r * 100 + i);
					ImGui::SetCursorPos(ImVec2(bx, by));
					bool clicked = ImGui::InvisibleButton("##pill", ImVec2(pw, ph));
					bool hovered = ImGui::IsItemHovered();
					bool selected = (i == pr.current);
					float& sa = pill_sel_anim[key];
					float& ha = pill_hov_anim[key];
					sa = AnimApproach(sa, selected ? 1.0f : 0.0f, 20.0f);
					ha = AnimApproach(ha, (hovered && !selected) ? 1.0f : 0.0f, 16.0f);
					if (sa > 0.001f)
						dl->AddRectFilled(P(bx, by), P(bx + pw, by + ph), UiColor(cvar.visual_menu_color_subtab_selected, a * sa), 14.0f);
					if (ha > 0.001f)
						dl->AddRectFilled(P(bx, by), P(bx + pw, by + ph), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.045f * a * ha)), 14.0f);
					ImVec4 col_v = ImLerp(muted_v, text_v, ha);
					col_v = ImLerp(col_v, white_v, sa);
					dl->AddText(pf, pfs, P(bx + 12.0f, by + (ph - psz.y) * 0.5f), ImGui::GetColorU32(col_v), pr.labels[i].c_str());
					ImGui::PopID();
					if (clicked)
					{
						if (pr.kind == 0) g_visual_sub = i;
						else if (pr.kind == 2)
						{
							cvar.menu_legit_global_section = (float)i;
							cvar.menu_legit_sub_section = 0.0f;
						}
						else if (pr.kind == 3) cvar.menu_legit_sub_section = (float)i;
					}
					bx += pw + 4.0f;
				}
			}		}

		float body_top = search_mode ? 102.0f : (102.0f + (float)pill_rows.size() * 35.0f);
		float list_x = 156.0f;
		float list_y = body_top + 12.0f;
		float list_h = (549.0f - body_top) - 24.0f;
		const float full_list_w = 724.0f;

		static std::string content_key = "";
		static float content_t = 1.0f;
		std::string new_key;
		if (search_mode)
		{
			new_key = "search";
		}
		else
		{
			char key_buf[96];
			snprintf(key_buf, sizeof(key_buf), "%d/%d/%d/%d/%d/%d/%d/%d/%d", tab, ragebottab, legitbottab, visualstab, g_visual_sub, misctab, sakuratab, luatab, servertab);
			new_key = key_buf;
		}
		if (just_opened || new_key != content_key)
		{
			content_key = new_key;
			content_t = 0.0f;
		}
		else
		{
			content_t = AnimApproach(content_t, 1.0f, 14.0f);
		}
		float slide_x = (1.0f - EaseOutCubic(content_t)) * 10.0f;

		if (search_mode)
		{
			std::vector<SearchEntry> searchEntries = CollectSearchEntries(g_search);

			char count_buf[48];
			snprintf(count_buf, sizeof(count_buf), "%d result%s", (int)searchEntries.size(), searchEntries.size() == 1 ? "" : "s");
			ImFont* count_font = SmallFont();
			const float count_fs = count_font->FontSize;
			const ImVec2 count_sz = count_font->CalcTextSizeA(count_fs, FLT_MAX, 0.0f, count_buf);
			dl->AddText(count_font, count_fs, ImVec2(root_pos.x + 608.0f - 12.0f - count_sz.x, root_pos.y + 28.0f - count_sz.y * 0.5f), Ui::MutedColor(a), count_buf);

			if (searchEntries.empty())
			{
				const float ecx = list_x + full_list_w * 0.5f + slide_x;
				const float ecy = list_y + list_h * 0.30f;
				const ImVec2 box_min(root_pos.x + list_x + 120.0f + slide_x, root_pos.y + ecy - 54.0f);
				const ImVec2 box_max(root_pos.x + list_x + full_list_w - 120.0f + slide_x, root_pos.y + ecy + 54.0f);
				dl->AddRectFilled(box_min, box_max, ImGui::GetColorU32(UiColorVec(cvar.visual_menu_color_widgets, 0.55f * a)), 12.0f);
				dl->AddRect(box_min, box_max, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.07f * a)), 12.0f, 0, 1.0f);

				ImFont* bf = RowFont();
				const float bfs = bf->FontSize;
				const char* empty_title = "No settings match";
				const ImVec2 esz = bf->CalcTextSizeA(bfs, FLT_MAX, 0.0f, empty_title);
				dl->AddText(bf, bfs, ImVec2(root_pos.x + ecx - esz.x * 0.5f, root_pos.y + ecy - 24.0f), Ui::TextColor(a), empty_title);

				char query_buf[160];
				snprintf(query_buf, sizeof(query_buf), "\"%s\"", g_search);
				ImFont* sf = SmallFont();
				const float sfs = sf->FontSize;
				const ImVec2 qsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, query_buf);
				dl->AddText(sf, sfs, ImVec2(root_pos.x + ecx - qsz.x * 0.5f, root_pos.y + ecy + 2.0f), Ui::AccentColor(a), query_buf);

				const char* empty_hint = "Try another keyword or clear the search";
				const ImVec2 hsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, empty_hint);
				dl->AddText(sf, sfs, ImVec2(root_pos.x + ecx - hsz.x * 0.5f, root_pos.y + ecy + 24.0f), Ui::MutedColor(a), empty_hint);
			}
			else
			{
				std::vector<Block> blocks;
				blocks.reserve(searchEntries.size());
				for (SearchEntry& e : searchEntries)
				{
					Block b = MakeRowBlock(&e.item, false, e.note, "");
					b.match = g_search;
					blocks.push_back(std::move(b));
				}
				RenderSingleColumn(blocks, list_x, list_y, full_list_w, list_h, slide_x);
			}
		}
		else
		{
			CollectCurrentPage();
			const auto& items = Ui::Items();
			std::vector<Block> blocks;
			blocks.reserve(items.size());
			BuildLayoutBlocks(items, CurrentLayoutKey(), blocks);

			bool preview = (tab == 2 && visualstab <= 2);
			bool target = false;
			bool target_rage = false;
			float* target_hitbox = nullptr;
			const float* target_fov = nullptr;

			if (!preview && tab == 0 && ragebottab == 0)
			{
				target = true;
				target_rage = true;
				target_hitbox = &cvar.rage[g_Local.weapon.m_iWeaponID].rage_hitbox;
				target_fov = &cvar.rage_fov;
			}
			else if (!preview && tab == 1 && (legitbottab == 0 || legitbottab == 1))
			{
				int weapon = Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section);

				if (weapon)
				{
					target = true;

					if (legitbottab == 0)
					{
						target_hitbox = &cvar.legit[weapon].hitbox;
						target_fov = &cvar.legit[weapon].fov;
					}
					else
					{
						target_hitbox = &cvar.legit[weapon].trigger_hitbox;
					}
				}
			}

			if (preview)
			{
				float list_w = full_list_w - 250.0f - 16.0f;
				DrawPreviewPanel(root_pos, list_x + list_w + 16.0f + slide_x, list_y, 250.0f, list_h);
				RenderSingleColumn(blocks, list_x, list_y, list_w, list_h, slide_x);
			}
			else if (target)
			{
				float list_w = full_list_w - 250.0f - 16.0f;
				DrawTargetPanel(root_pos, list_x + list_w + 16.0f + slide_x, list_y, 250.0f, list_h, target_hitbox, target_fov, target_rage);
				RenderSingleColumn(blocks, list_x, list_y, list_w, list_h, slide_x);
			}
			else if (tab == 4 || tab == 5 || tab == 6 || (tab == 3 && misctab == 1))
			{
				// Sakura, Lua and Players contain full-width custom panels; keep them in one column.
				RenderSingleColumn(blocks, list_x, list_y, full_list_w, list_h, slide_x);
			}
			else
			{
				RenderTwoColumns(blocks, list_x, list_y, full_list_w, list_h, slide_x);
			}
		}
	}
	ImGui::End();
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(4);
}

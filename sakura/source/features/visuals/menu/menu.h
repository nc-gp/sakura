#ifndef _IMGUIMENU_
#define _IMGUIMENU_

namespace Sakura
{
	namespace Menu
	{
		namespace Fonts
		{
			extern ImFont* defaultFont;
			extern ImFont* icons;
			extern ImFont* titleTabFont;
			extern ImFont* titleCheatFont;
			extern ImFont* weaponsFont;
		};

		extern int itemWidth;
		extern int currentAlphaFade;

		ImColor GetMenuColor(float alpha = 1.f);
		int CheckWeapon(float global, float sub);
		void HudKeyBind(float& key, const char* keyname, ImVec2 size = {}, bool old = false);
		void HudMenuBind(float& key);
	};
};

char* KeyEventChar(int Key);

extern bool changeWindowFocus;
extern bool keysmenu[256];
extern bool bShowMenu;
extern int tab;
extern int visualstab;
void DrawMenuWindow();

#endif

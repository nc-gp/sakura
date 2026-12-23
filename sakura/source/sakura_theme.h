#ifndef _SAKURA_THEME_
#define _SAKURA_THEME_

#include "../../imgui/imgui.h"

// Single source of truth for the Sakura look, shared by the loader and the
// in-game menu. Keep the injector and the menu visually in sync here.
namespace Sakura
{
	namespace Theme
	{
		// palette - dark plum with a soft pink accent
		inline const ImVec4 BackgroundTop(0.09f, 0.07f, 0.10f, 1.0f);
		inline const ImVec4 BackgroundBottom(0.06f, 0.04f, 0.07f, 1.0f);
		inline const ImVec4 Accent(0.97f, 0.50f, 0.70f, 1.0f);
		inline const ImVec4 AccentDark(0.55f, 0.20f, 0.35f, 1.0f);
		inline const ImVec4 Text(0.95f, 0.94f, 0.95f, 1.0f);
		inline const ImVec4 TextDim(0.55f, 0.51f, 0.56f, 1.0f);
		inline const ImVec4 Panel(1.0f, 1.0f, 1.0f, 0.05f);
		inline const ImVec4 SwitchOff(0.22f, 0.19f, 0.25f, 1.0f);
		inline const ImVec4 Success(0.48f, 0.85f, 0.56f, 1.0f);
		inline const ImVec4 Warning(0.98f, 0.66f, 0.28f, 1.0f);
		inline const ImVec4 Error(0.96f, 0.33f, 0.38f, 1.0f);

		// in-game menu surfaces
		inline const ImVec4 MenuHeader(0.10f, 0.08f, 0.12f, 1.0f);
		inline const ImVec4 MenuItems(0.09f, 0.07f, 0.10f, 1.0f);
		inline const ImVec4 MenuWidgets(0.12f, 0.10f, 0.14f, 1.0f);
		inline const ImVec4 MenuFooter(0.10f, 0.08f, 0.12f, 1.0f);
		inline const ImVec4 MenuTabSelected(0.17f, 0.13f, 0.19f, 1.0f);
		inline const ImVec4 MenuSubtabSelected(0.24f, 0.16f, 0.24f, 1.0f);

		// geometry
		constexpr float MenuRounding = 10.0f;
		constexpr float PanelRounding = 8.0f;
		constexpr float ButtonRounding = 8.0f;
		constexpr float InjectorWidth = 420.0f;
		constexpr float InjectorHeight = 520.0f;
	}
}

#endif

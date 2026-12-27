#include "../../../client.h"

int StudioCheckBBox(void)
{
	if (Sakura::Preview3D::IsRendering())
		return 1;

	if ((cvar.rage_active && cvar.rage_fov > 45) ||
		(cvar.legit[g_Local.weapon.m_iWeaponID].active && cvar.legit[g_Local.weapon.m_iWeaponID].fov > 45) ||
		(cvar.knifebot_active && cvar.knifebot_fov > 45))
		return 1;
	return g_Studio.StudioCheckBBox();
}

void StudioSetRemapColors(int top, int bottom)
{
	if (Sakura::Preview3D::IsRendering())
	{
		g_Studio.StudioSetRemapColors(top, bottom);
		return;
	}

	Sakura::Hitboxes::Get();
	g_Studio.StudioSetRemapColors(top, bottom);
}

void StudioDrawPoints()
{
	if (Sakura::Preview3D::IsRendering())
	{
		Sakura::Preview3D::ApplyDrawState();
		g_Studio.StudioDrawPoints();
		return;
	}

	Sakura::Hands::Remove();
	g_Studio.StudioDrawPoints();
}

void HookStudioFunctions()
{
	g_pStudio->StudioEntityLight = Sakura::Light::Studio;
	g_pStudio->StudioDrawPoints = StudioDrawPoints;
	g_pStudio->StudioSetRemapColors = StudioSetRemapColors;
	g_pStudio->StudioCheckBBox = StudioCheckBBox;
}
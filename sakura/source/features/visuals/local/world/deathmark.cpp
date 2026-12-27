#include "../../../../client.h"

bool DM_Once[33];

namespace
{
	double g_dmStartTime[33] = {};
	double g_dmPendingSince[33] = {};
	bool g_dmHasSnapshot[33] = {};
	double g_dmCurrentTime = 0.0;
	bool g_dmVisibleAddedThisFrame = false;

	void SetMarkColor(cl_entity_s& mark, const ImRGBA& color)
	{
		mark.curstate.rendercolor.r = static_cast<byte>(color.r * 255.0f);
		mark.curstate.rendercolor.g = static_cast<byte>(color.g * 255.0f);
		mark.curstate.rendercolor.b = static_cast<byte>(color.b * 255.0f);
	}

	void CaptureSnapshot(const int index, cl_entity_s* ent, const double time)
	{
		for (int pass = 0; pass < 2; ++pass)
		{
			cl_entity_s& mark = g_Player[index].playerDeathMark[pass];
			mark = *ent;
			mark.index = index;
			mark.player = 1;
			mark.trivial_accept = 777;
			mark.origin = ent->origin;
			mark.angles = ent->angles;
			mark.curstate.origin = ent->origin;
			mark.curstate.angles = ent->angles;
			// Freeze at the first frame of the pose at death instead of playing
			// the death animation through to the collapsed final frame.
			mark.curstate.frame = 0.0f;
			mark.curstate.animtime = static_cast<float>(time);
			mark.curstate.framerate = 0.0f;
			mark.curstate.weaponmodel = 0;
			mark.curstate.renderfx = 0;
			mark.curstate.rendermode = 0;
			mark.curstate.renderamt = 0;
		}
	}
}

void DeathMark::Trigger(const int playerIndex)
{
	if (playerIndex <= 0 || playerIndex >= 33)
		return;

	DM_Once[playerIndex] = true;
	g_dmHasSnapshot[playerIndex] = false;
	g_dmPendingSince[playerIndex] = -1.0;
	g_Player[playerIndex].deathMark = true;
}

void DeathMark::Clear(const int playerIndex)
{
	if (playerIndex <= 0 || playerIndex >= 33)
		return;

	g_Player[playerIndex].deathMark = false;
	DM_Once[playerIndex] = false;
	g_dmHasSnapshot[playerIndex] = false;
	g_dmPendingSince[playerIndex] = -1.0;
	g_dmStartTime[playerIndex] = 0.0;
}

void DeathMark::Reset()
{
	for (int i = 0; i < 33; ++i)
	{
		g_Player[i].deathMark = false;
		DM_Once[i] = false;
		g_dmHasSnapshot[i] = false;
		g_dmPendingSince[i] = -1.0;
		g_dmStartTime[i] = 0.0;
	}
	g_dmVisibleAddedThisFrame = false;
}

void DeathMark::Update(const double currentTime)
{
	g_dmCurrentTime = currentTime;
	g_dmVisibleAddedThisFrame = false;

	for (int index = 1; index < 33; ++index)
	{
		if (!g_Player[index].deathMark)
			continue;

		if (!cvar.visual_deathmark_enable)
		{
			Clear(index);
			continue;
		}

		// A respawned/alive player must not keep a stale deathmark ghost.
		if (g_Player[index].bAliveInScoreTab && g_Player[index].iHealth > 0)
		{
			Clear(index);
			continue;
		}

		if (!g_dmHasSnapshot[index])
		{
			if (g_dmPendingSince[index] < 0.0)
				g_dmPendingSince[index] = currentTime;

			cl_entity_s* ent = g_Engine.GetEntityByIndex ? g_Engine.GetEntityByIndex(index) : nullptr;
			if (ent && ent->player && ent->model)
			{
				CaptureSnapshot(index, ent, currentTime);
				g_dmStartTime[index] = currentTime;
				g_dmHasSnapshot[index] = true;
			}
			else if (currentTime - g_dmPendingSince[index] > 1.0)
			{
				Clear(index);
				continue;
			}
			else
			{
				continue;
			}
		}

		const double duration = cvar.visual_deathmark_seconds;
		if (duration <= 0.0 || currentTime - g_dmStartTime[index] >= duration)
			Clear(index);
	}
}

void DeathMark::AddVisibleEntities()
{
	if (g_dmVisibleAddedThisFrame || !cvar.visual_deathmark_enable || !Sakura::ScreenShot::IsVisuals())
		return;

	g_dmVisibleAddedThisFrame = true;

	const double duration = cvar.visual_deathmark_seconds;
	for (int index = 1; index < 33; ++index)
	{
		if (!g_Player[index].deathMark || !g_dmHasSnapshot[index])
			continue;

		const double elapsed = g_dmCurrentTime - g_dmStartTime[index];
		const double remaining = duration - elapsed;
		if (remaining <= 0.0)
		{
			Clear(index);
			continue;
		}

		double fadeWindow = duration * 0.2;
		if (fadeWindow > 0.75)
			fadeWindow = 0.75;
		if (fadeWindow < 0.001)
			fadeWindow = 0.001;

		float fade = 1.0f;
		if (remaining < fadeWindow)
		{
			fade = static_cast<float>(remaining / fadeWindow);
			if (fade < 0.0f) fade = 0.0f;
			else if (fade > 1.0f) fade = 1.0f;
			fade = fade * fade * (3.0f - 2.0f * fade);
		}

		const ImRGBA color = Sakura::Color::GetCustomizedColor(cvar.visual_deathmark_color, cvar.rainbow_deathmark_glow);

		if (cvar.visual_deathmark_glow)
		{
			const int thickness = static_cast<int>(cvar.visual_deathmark_glow_thickness * fade + 0.5f);
			if (thickness >= 1)
			{
				cl_entity_s& glowMark = g_Player[index].playerDeathMark[0];
				glowMark.curstate.rendermode = 0;
				glowMark.curstate.renderfx = kRenderFxGlowShell;
				glowMark.curstate.renderamt = thickness;
				SetMarkColor(glowMark, color);

				if (g_Engine.CL_CreateVisibleEntity)
					g_Engine.CL_CreateVisibleEntity(ET_PLAYER, &glowMark);
			}
		}

		const float opacity = cvar.visual_deathmark_transparency * fade;
		if (opacity >= 1.0f)
		{
			cl_entity_s& addMark = g_Player[index].playerDeathMark[1];
			addMark.curstate.rendermode = kRenderTransAdd;
			addMark.curstate.renderfx = 0;
			addMark.curstate.renderamt = static_cast<int>(opacity + 0.5f);
			SetMarkColor(addMark, color);

			if (g_Engine.CL_CreateVisibleEntity)
				g_Engine.CL_CreateVisibleEntity(ET_PLAYER, &addMark);
		}
	}
}

bool DeathMark::IsMarkEntity(const cl_entity_s* ent)
{
	if (!ent || ent->index <= 0 || ent->index >= 33)
		return false;

	return ent == &g_Player[ent->index].playerDeathMark[0]
		|| ent == &g_Player[ent->index].playerDeathMark[1];
}

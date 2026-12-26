#include "../../client.h"

int Sakura::ScreenShot::Type = -1;
int Sakura::ScreenShot::SkippedFrames = 0;
bool Sakura::ScreenShot::DrawVisuals = true;
bool Sakura::ScreenShot::CanMakeScreen = false;

bool Sakura::ScreenShot::IsDrawing()
{
	return (DrawVisuals && GetTickCount() - HudRedraw <= 100);
}

bool Sakura::ScreenShot::IsVisuals()
{
	return (DrawVisuals && (!cvar.route_auto || cvar.route_draw_visual) && GetTickCount() - HudRedraw <= 100);
}

void Sakura::ScreenShot::Run()
{
	if (!bInitializeImGui)
	{
		DrawVisuals = true;
		CanMakeScreen = false;
		SkippedFrames = 0;
		Type = -1;
		return;
	}

	if (!cvar.antiss_active)
	{
		if (!DrawVisuals || Type != -1)
		{
			DrawVisuals = true;
			CanMakeScreen = false;
			SkippedFrames = 0;
			Type = -1;

			if (cvar.antiss_minmodels)
				g_Engine.pfnClientCmd(/*cl_minmodels 1*/"cl_minmodels 1");
		}
		return;
	}

	if (DrawVisuals)
		return;

	SkippedFrames++;

	if (SkippedFrames > 4)
	{
		DrawVisuals = true;
		SkippedFrames = 0;
		CanMakeScreen = true;

		if (cvar.antiss_minmodels)
			g_Engine.pfnClientCmd(/*cl_minmodels 1*/"cl_minmodels 1");
	}

	if (CanMakeScreen)
	{
		CanMakeScreen = false;

		const int pending = Type;
		Type = -1;

		if (pending == MAKING_SCREENSHOT)
			Screenshot_s();
		else if (pending == MAKING_SNAPSHOT)
			Snapshot_s();
	}
}

void Sakura::ScreenShot::Snapshot()
{
	if (!cvar.antiss_active)
	{
		Snapshot_s();
		return;
	}

	Type = MAKING_SNAPSHOT;
	DrawVisuals = false;
	CanMakeScreen = false;
	SkippedFrames = 0;

	if (cvar.antiss_minmodels)
		g_Engine.pfnClientCmd(/*cl_minmodels 0*/"cl_minmodels 0");
}

void Sakura::ScreenShot::Screenshot()
{
	if (!cvar.antiss_active)
	{
		Screenshot_s();
		return;
	}

	Type = MAKING_SCREENSHOT;
	DrawVisuals = false;
	CanMakeScreen = false;
	SkippedFrames = 0;

	if (cvar.antiss_minmodels)
		g_Engine.pfnClientCmd(/*cl_minmodels 0*/"cl_minmodels 0");
}
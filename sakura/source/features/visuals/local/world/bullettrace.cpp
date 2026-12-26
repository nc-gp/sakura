#include "../../../../client.h"

int localLastAmmo;

namespace
{
	typedef void (__cdecl* EV_HLDM_FireBullets_t)(
		int idx, float* forward, float* right, float* up, int cShots,
		float* vecSrc, float* vecDirShooting, float* vecSpread, float flDistance,
		int iBulletType, int iTracerFreq, int* tracerCount, int iPenetration);

	typedef void (*EV_PlayerTrace_t)(float* start, float* end, int traceFlags, int ignore_pe, pmtrace_t* tr);

	EV_HLDM_FireBullets_t EV_HLDM_FireBullets_s = nullptr;
	EV_PlayerTrace_t pEV_PlayerTrace = nullptr;

	bool g_fireBulletsHookActive = false;
	bool g_enemyHookActive[33] = {};

	struct CapturedBulletTrace
	{
		Vector start;
		Vector end;
	};

	constexpr int kMaxCapturedBulletTraces = 32;
	CapturedBulletTrace g_capturedTraces[kMaxCapturedBulletTraces];
	int g_capturedTraceCount = 0;

	bool g_captureActive = false;

	bool IsLocalPlayerIndex(const int idx)
	{
		if (g_Engine.GetLocalPlayer)
		{
			cl_entity_s* local = g_Engine.GetLocalPlayer();
			if (local)
				return idx == local->index;
		}

		return pmove && idx == pmove->player_index + 1;
	}

	void StoreCapturedTrace(const float* start, const float* end)
	{
		if (!start || !end || g_capturedTraceCount >= kMaxCapturedBulletTraces)
			return;

		const float delta = fabsf(end[0] - start[0]) + fabsf(end[1] - start[1]) + fabsf(end[2] - start[2]);
		if (delta < 0.01f)
			return;

		CapturedBulletTrace& trace = g_capturedTraces[g_capturedTraceCount++];
		trace.start = Vector(start[0], start[1], start[2]);
		trace.end = Vector(end[0], end[1], end[2]);
	}

	void Hooked_EV_PlayerTrace(float* start, float* end, int traceFlags, int ignore_pe, pmtrace_t* tr)
	{
		pEV_PlayerTrace(start, end, traceFlags, ignore_pe, tr);

		if (!g_captureActive || !tr)
			return;

		StoreCapturedTrace(start, tr->endpos);
	}

	void SpawnLocalBeams(const int beamIndex)
	{
		if (g_capturedTraceCount <= 0)
		{
			// Fallback matching oxware's calculation when the trace capture path is unavailable.
			return;
		}

		for (int i = 0; i < g_capturedTraceCount; i++)
		{
			Vector start = g_capturedTraces[i].start;
			Vector end = g_capturedTraces[i].end;
			g_Engine.pEfxAPI->R_BeamPoints(start, end, beamIndex, cvar.visual_bullet_trace_local_liveness, cvar.visual_bullet_trace_local_thickness, 0, cvar.visual_bullet_trace_local_color[3], 2, 0, 0, cvar.visual_bullet_trace_local_color[0], cvar.visual_bullet_trace_local_color[1], cvar.visual_bullet_trace_local_color[2]);
		}
	}

	void SpawnEnemyBeams(const int beamIndex, const int idx)
	{
		const ImRGBA color = Sakura::Colors::GetTeamColor(idx);

		for (int i = 0; i < g_capturedTraceCount; i++)
		{
			Vector start = g_capturedTraces[i].start;
			Vector end = g_capturedTraces[i].end;
			g_Engine.pEfxAPI->R_BeamPoints(start, end, beamIndex, 0.001f, 0.9f, 0, 32, 2, 0, 0, color.r, color.g, color.b);
		}
	}

	void __cdecl Hooked_EV_HLDM_FireBullets(int idx, float* forward, float* right, float* up, int cShots,
		float* vecSrc, float* vecDirShooting, float* vecSpread, float flDistance,
		int iBulletType, int iTracerFreq, int* tracerCount, int iPenetration)
	{
		const bool local = IsLocalPlayerIndex(idx);
		const bool visuals = Sakura::ScreenShot::IsVisuals();
		const bool captureLocal = local && cvar.visual_bullet_trace_local != 0.0f && visuals;
		const bool captureEnemy = !local && cvar.visual_bullet_trace != 0.0f && visuals;

		g_captureActive = captureLocal || (captureEnemy && pEV_PlayerTrace != nullptr);
		g_capturedTraceCount = 0;

		EV_HLDM_FireBullets_s(idx, forward, right, up, cShots, vecSrc, vecDirShooting, vecSpread, flDistance, iBulletType, iTracerFreq, tracerCount, iPenetration);

		g_captureActive = false;

		if (captureEnemy && g_capturedTraceCount > 0 && idx >= 1 && idx < 33)
			g_enemyHookActive[idx] = true;

		if ((!captureLocal && !captureEnemy) || !g_Engine.pEfxAPI || !g_Engine.pEventAPI)
			return;

		const int beamIndex = g_Engine.pEventAPI->EV_FindModelIndex("sprites/laserbeam.spr");
		if (beamIndex <= 0)
			return;

		if (g_capturedTraceCount > 0)
		{
			if (local)
				SpawnLocalBeams(beamIndex);
			else
				SpawnEnemyBeams(beamIndex, idx);
			return;
		}

		if (local && vecSrc && vecDirShooting && right && up && vecSpread)
		{
			Vector source(vecSrc);
			Vector direction(vecDirShooting);
			const Vector rightVec(right);
			const Vector upVec(up);
			direction = direction + rightVec * vecSpread[0] + upVec * vecSpread[1];
			Vector end = source + direction * flDistance;

			pmtrace_t tr = {};
			g_Engine.pEventAPI->EV_SetTraceHull(2);
			g_Engine.pEventAPI->EV_PlayerTrace(source, end, PM_GLASS_IGNORE, -1, &tr);

			Vector impact(tr.endpos);
			g_Engine.pEfxAPI->R_BeamPoints(source, impact, beamIndex, cvar.visual_bullet_trace_local_liveness, cvar.visual_bullet_trace_local_thickness, 0, cvar.visual_bullet_trace_local_color[3], 2, 0, 0, cvar.visual_bullet_trace_local_color[0], cvar.visual_bullet_trace_local_color[1], cvar.visual_bullet_trace_local_color[2]);
		}
	}
}

bool BulletTrace::Hook()
{
	EV_HLDM_FireBullets_s = reinterpret_cast<EV_HLDM_FireBullets_t>(c_Offset.FindFireBullets());
	if (!EV_HLDM_FireBullets_s)
		return false;

	const DWORD fireBulletsAddress = reinterpret_cast<DWORD>(EV_HLDM_FireBullets_s);

	if (!Sakura::Hooks::Attach(&(PVOID&)EV_HLDM_FireBullets_s, reinterpret_cast<PVOID>(Hooked_EV_HLDM_FireBullets), "EV_HLDM_FireBullets"))
		return false;

	g_fireBulletsHookActive = true;

	if (g_pEngine && g_pEngine->pEventAPI && g_pEngine->pEventAPI->EV_PlayerTrace)
	{
		pEV_PlayerTrace = g_pEngine->pEventAPI->EV_PlayerTrace;
		PVOID detour = reinterpret_cast<PVOID>(Hooked_EV_PlayerTrace);

		if (!Sakura::Hooks::Patch(&g_pEngine->pEventAPI->EV_PlayerTrace, &detour, sizeof(detour), "event_api.EV_PlayerTrace"))
		{
			pEV_PlayerTrace = nullptr;
			Sakura::Log::File("[bullet] failed to patch event_api.EV_PlayerTrace; using fallback local trace");
		}
	}
	else
	{
		Sakura::Log::File("[bullet] event_api.EV_PlayerTrace unavailable; using fallback local trace");
	}

	Sakura::Log::File("[bullet] EV_HLDM_FireBullets hook installed at 0x%08X", fireBulletsAddress);
	return true;
}

void BulletTrace::Local(struct usercmd_s* cmd)
{
	if (g_fireBulletsHookActive)
		return;

	if (!cvar.visual_bullet_trace_local)
		return;

	if (!Sakura::ScreenShot::IsVisuals())
		return;

	int g_iShotsFired = g_Local.weapon.m_iShotsFired;

	if (g_iShotsFired > localLastAmmo || CanAttack() && !IsFreezePeriod() && cmd->buttons & IN_ATTACK && IsCurWeaponSniper())
	{
		Vector vForward;
		Vector vAngle = cmd->viewangles;
		Vector vEye = pmove->origin + pmove->view_ofs;

		g_Engine.pfnAngleVectors(vAngle, vForward, NULL, NULL);

		int beamindex = g_Engine.pEventAPI->EV_FindModelIndex("sprites/laserbeam.spr");
		pmtrace_t tr;

		g_Engine.pEventAPI->EV_SetTraceHull(2);

		Vector vEnd = vEye + vForward * 8192;

		g_Engine.pEventAPI->EV_PlayerTrace(vEye, vEnd, PM_GLASS_IGNORE, -1, &tr);
		g_Engine.pEfxAPI->R_BeamPoints(vEye, tr.endpos, beamindex, cvar.visual_bullet_trace_local_liveness, cvar.visual_bullet_trace_local_thickness, 0, cvar.visual_bullet_trace_local_color[3], 2, 0, 0, cvar.visual_bullet_trace_local_color[0], cvar.visual_bullet_trace_local_color[1], cvar.visual_bullet_trace_local_color[2]);
	}

	if (g_iShotsFired > 600)
		g_iShotsFired = 1;

	localLastAmmo = g_iShotsFired;
}

void BulletTrace::Enemy(struct cl_entity_s* ent)
{
	if (cvar.visual_bullet_trace || cvar.visual_line_of_sight)
	{
		int beamindex = g_Engine.pEventAPI->EV_FindModelIndex("sprites/laserbeam.spr");

		Vector vecStart, vecEnd, vecEnd2, vecForward;

		pmtrace_t tr;
		pmtrace_t tr2;

		// angles, forward, right, up
		g_Engine.pfnAngleVectors(ent->angles, vecForward, NULL, NULL);
		vecForward.z = -vecForward.z;

		vecStart = g_Player[ent->index].vEye;
		vecEnd = vecStart + vecForward * 8192;
		vecEnd2 = vecStart + vecForward * cvar.visual_line_of_sight_distance;

		g_Engine.pEventAPI->EV_SetTraceHull(2);
		g_Engine.pEventAPI->EV_PlayerTrace(vecStart, vecEnd, PM_GLASS_IGNORE, -1, &tr);
		g_Engine.pEventAPI->EV_PlayerTrace(vecStart, vecEnd2, PM_GLASS_IGNORE, -1, &tr2);

		if (cvar.visual_line_of_sight)
		{
			g_Engine.pEfxAPI->R_BeamPoints(vecStart, tr2.endpos, beamindex, 0.001f, 0.9f, 0, 32, 2, 0, 0, cvar.visual_line_of_sight_color[0], cvar.visual_line_of_sight_color[1], cvar.visual_line_of_sight_color[2]);
		}

		if (cvar.visual_bullet_trace && !g_enemyHookActive[ent->index])
		{
			int seq = Cstrike_SequenceInfo[ent->curstate.sequence];

			if (seq == SEQUENCE_SHOOT)
			{
				ImRGBA playerBeamColor = Sakura::Colors::GetTeamColor(ent->index);

				g_Engine.pEfxAPI->R_BeamPoints(vecStart, tr.endpos, beamindex, 0.001f, 0.9f, 0, 32, 2, 0, 0, playerBeamColor.r, playerBeamColor.g, playerBeamColor.b);
			}
		}
	}
}

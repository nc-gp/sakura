#include "../../../../client.h"

int localLastAmmo;

namespace
{
	typedef void (__cdecl* EV_HLDM_FireBullets_t)(
		int idx, float* forward, float* right, float* up, int cShots,
		float* vecSrc, float* vecDirShooting, float* vecSpread, float flDistance,
		int iBulletType, int iTracerFreq, int* tracerCount, int iPenetration);

	EV_HLDM_FireBullets_t EV_HLDM_FireBullets_s = nullptr;

	bool g_fireBulletsHookActive = false;
	bool g_enemyHookActive[33] = {};
	bool g_hasCapturedShotAngles = false;
	float g_capturedShotAngles[3] = {};
	uint64_t g_capturedShotTick = 0;
	int g_capturedShotDamage = 0;
	float g_capturedShotRangeModifier = 1.0f;

	void CaptureLocalShotAngles(const usercmd_s* cmd)
	{
		if (!cmd || !pmove || !(cmd->buttons & IN_ATTACK) || !Sakura::Player::Local::IsAlive())
			return;

		// Capture the final local usercmd view angles (after aimbot/nospread/antiaim)
		// plus the current punch angle, matching the server's bullet direction even
		// when silent aim keeps the client camera on its original view.
		g_capturedShotAngles[0] = cmd->viewangles[0] + g_Local.vPunchangle.x;
		g_capturedShotAngles[1] = cmd->viewangles[1] + g_Local.vPunchangle.y;
		g_capturedShotAngles[2] = cmd->viewangles[2] + g_Local.vPunchangle.z;
		g_capturedShotDamage = CurDamage();
		g_capturedShotRangeModifier = CurWallPierce();
		g_capturedShotTick = GetTickCount64();
		g_hasCapturedShotAngles = true;
	}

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

	Vector TraceWorldRay(Vector source, Vector direction, const float flDistance)
	{
		Vector end = source + direction * flDistance;

		pmtrace_t* trace = nullptr;
		if (pmove && pmove->PM_TraceLine)
			trace = pmove->PM_TraceLine(source, end, PM_TRACELINE_ANYVISIBLE, pmove->usehull, -1);
		else if (g_Engine.PM_TraceLine)
			trace = g_Engine.PM_TraceLine(source, end, PM_TRACELINE_ANYVISIBLE, pmove ? pmove->usehull : 0, -1);

		return trace ? Vector(trace->endpos) : end;
	}

	Vector TraceBulletPath(const float* vecSrc, const float* vecDirShooting, const float* right, const float* up, const float* vecSpread, const float flDistance)
	{
		const Vector source(vecSrc[0], vecSrc[1], vecSrc[2]);
		Vector direction(vecDirShooting[0], vecDirShooting[1], vecDirShooting[2]);
		const Vector rightVec(right[0], right[1], right[2]);
		const Vector upVec(up[0], up[1], up[2]);

		direction = direction + rightVec * vecSpread[0] + upVec * vecSpread[1];
		return TraceWorldRay(source, direction, flDistance);
	}

	const playeraim_t* FindPlayerAim(const int index)
	{
		for (const playeraim_t& aim : PlayerAim)
		{
			if (aim.index == index)
				return &aim;
		}
		return nullptr;
	}

	struct PlayerHitInfo
	{
		float fraction = 1.0f;
		int playerIndex = 0;
		int hitGroup = 0;
	};

	PlayerHitInfo FindPlayerHit(const Vector& start, const Vector& end, const int shooterIdx)
	{
		PlayerHitInfo best;
		const Vector delta = end - start;
		const float length = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
		if (length <= 0.0001f)
			return best;

		const Vector rayDirection = delta * (1.0f / length);
		const int maxClients = g_Engine.GetMaxClients ? g_Engine.GetMaxClients() : 32;
		const int shooterTeam = (shooterIdx >= 0 && shooterIdx < 33) ? g_Player[shooterIdx].iTeam : 0;

		for (int i = 1; i <= maxClients; i++)
		{
			if (i == shooterIdx)
				continue;

			if (!Sakura::Player::IsAlive(i))
				continue;

			if (g_Player[i].iTeam == 0 || g_Player[i].iTeam == shooterTeam)
				continue;

			const playeraim_t* aim = FindPlayerAim(i);
			if (aim && !aim->PlayerAimHitbox.empty())
			{
				// PlayerAim holds the transformed studio hitboxes from the latest
				// rendered frame; tracing those clips head/body shots exactly and
				// follows the real model pose rather than the player hull.
				const float maxDistance = length * best.fraction;
				for (const playeraimhitbox_t& hitbox : aim->PlayerAimHitbox)
				{
					float hitDistance = 0.0f;
					if (!Sakura::Aimbot::RayIntersectsHitbox(hitbox, start, rayDirection, maxDistance, hitDistance))
						continue;

					const float fraction = hitDistance / length;
					if (fraction < best.fraction)
					{
						best.fraction = fraction;
						best.playerIndex = i;
						best.hitGroup = hitbox.group;
						if (best.hitGroup == 0 && hitbox.index == Sakura::Hitboxes::HITBOX_HEAD)
							best.hitGroup = 1;
					}
				}
				continue;
			}

			cl_entity_s* ent = g_Engine.GetEntityByIndex(i);
			if (!ent || !ent->player)
				continue;

			Vector mins = ent->curstate.mins;
			Vector maxs = ent->curstate.maxs;
			if (mins.IsZero() || maxs.IsZero())
			{
				mins = Vector(-16.0f, -16.0f, -36.0f);
				maxs = Vector(16.0f, 16.0f, 36.0f);
			}

			const Vector boxMin(ent->origin.x + mins.x, ent->origin.y + mins.y, ent->origin.z + mins.z);
			const Vector boxMax(ent->origin.x + maxs.x, ent->origin.y + maxs.y, ent->origin.z + maxs.z);

			float tMin = 0.0f;
			float tMax = best.fraction;
			bool miss = false;

			for (int axis = 0; axis < 3; axis++)
			{
				const float origin = start[axis];
				const float direction = delta[axis];
				const float bmin = boxMin[axis];
				const float bmax = boxMax[axis];

				if (fabsf(direction) < 0.0001f)
				{
					if (origin < bmin || origin > bmax)
					{
						miss = true;
						break;
					}
					continue;
				}

				float t1 = (bmin - origin) / direction;
				float t2 = (bmax - origin) / direction;
				if (t1 > t2)
				{
					const float swap = t1;
					t1 = t2;
					t2 = swap;
				}

				if (t1 > tMin)
					tMin = t1;
				if (t2 < tMax)
					tMax = t2;

				if (tMin > tMax)
				{
					miss = true;
					break;
				}
			}

			if (!miss && tMin >= 0.0f && tMin < best.fraction)
			{
				best.fraction = tMin;
				best.playerIndex = i;
				best.hitGroup = 0;

				const float span = boxMax.z - boxMin.z;
				if (span > 0.0f)
				{
					const float hitZ = start.z + delta.z * tMin;
					const float relative = (hitZ - boxMin.z) / span;
					if (relative >= 0.80f)
						best.hitGroup = 1;
					else if (relative >= 0.50f)
						best.hitGroup = 2;
					else if (relative >= 0.35f)
						best.hitGroup = 3;
					else
						best.hitGroup = 6;
				}
			}
		}

		return best;
	}

	int CalculateEstimatedDamage(const int hitGroup, const float distance)
	{
		const int baseDamage = (g_hasCapturedShotAngles && g_capturedShotDamage > 0) ? g_capturedShotDamage : CurDamage();
		if (baseDamage <= 0)
			return 0;

		float rangeModifier = g_hasCapturedShotAngles ? g_capturedShotRangeModifier : CurWallPierce();
		if (rangeModifier <= 0.0f || rangeModifier > 1.0f)
			rangeModifier = 1.0f;

		float damage = static_cast<float>(baseDamage) * powf(rangeModifier, distance / 500.0f);
		switch (hitGroup)
		{
		case 1:
			damage *= 4.0f;
			break;
		case 3:
			damage *= 1.25f;
			break;
		case 6:
		case 7:
			damage *= 0.75f;
			break;
		default:
			break;
		}

		const int rounded = static_cast<int>(damage + 0.5f);
		return rounded > 0 ? rounded : 0;
	}

	bool DidSpreadCauseMiss(const int idx, const float* vecSrc, const float* vecDirShooting, const float* right, const float* up, const float* vecSpread, const float flDistance)
	{
		const Vector source(vecSrc[0], vecSrc[1], vecSrc[2]);
		const Vector actualEnd = TraceBulletPath(vecSrc, vecDirShooting, right, up, vecSpread, flDistance);
		if (FindPlayerHit(source, actualEnd, idx).fraction < 1.0f)
			return false;

		const Vector centerDirection(vecDirShooting[0], vecDirShooting[1], vecDirShooting[2]);
		const Vector centerEnd = TraceWorldRay(source, centerDirection, flDistance);
		return FindPlayerHit(source, centerEnd, idx).fraction < 1.0f;
	}

	void SpawnBeam(const int beamIndex, Vector start, Vector end, const bool local, const int idx)
	{
		if (local)
		{
			g_Engine.pEfxAPI->R_BeamPoints(start, end, beamIndex, cvar.visual_bullet_trace_local_liveness, cvar.visual_bullet_trace_local_thickness, 0, cvar.visual_bullet_trace_local_color[3], 2, 0, 0, cvar.visual_bullet_trace_local_color[0], cvar.visual_bullet_trace_local_color[1], cvar.visual_bullet_trace_local_color[2]);
		}
		else
		{
			const ImRGBA color = Sakura::Colors::GetTeamColor(idx);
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

		const float* effectiveDir = vecDirShooting;
		const float* effectiveRight = right;
		const float* effectiveUp = up;
		float localForward[3] = {};
		float localRight[3] = {};
		float localUp[3] = {};

		// Local server events keep the event angles on the visual camera during
		// silent aim. Prefer the captured firing-command angles so the trace and
		// spread-miss alert follow the actual bullet direction.
		if (local && g_hasCapturedShotAngles && GetTickCount64() - g_capturedShotTick <= 2000 && g_Engine.pfnAngleVectors)
		{
			g_Engine.pfnAngleVectors(g_capturedShotAngles, localForward, localRight, localUp);
			effectiveDir = localForward;
			effectiveRight = localRight;
			effectiveUp = localUp;
		}

		Vector beamStart, beamEnd;
		bool haveBulletPath = false;

		const bool hasShotArgs = vecSrc && effectiveDir && effectiveRight && effectiveUp && vecSpread;

		// Health estimation follows the event's own shot basis rather than the
		// captured cmd angles. The cmd snapshot can be a frame/newer than the shot
		// event (recoil/interpolation), which made missed shots register hits.
		if (local && cvar.visual_health != 0.0f && vecSrc && vecDirShooting && right && up && vecSpread)
		{
			const Vector source(vecSrc);
			const Vector worldEnd = TraceBulletPath(vecSrc, vecDirShooting, right, up, vecSpread, flDistance);
			const PlayerHitInfo hit = FindPlayerHit(source, worldEnd, idx);
			if (hit.fraction < 1.0f && hit.playerIndex > 0 && hit.playerIndex < 33)
			{
				const Vector hitPoint(
					source.x + (worldEnd.x - source.x) * hit.fraction,
					source.y + (worldEnd.y - source.y) * hit.fraction,
					source.z + (worldEnd.z - source.z) * hit.fraction);
				const Vector hitDelta = hitPoint - source;
				const float hitDistance = sqrtf(hitDelta.x * hitDelta.x + hitDelta.y * hitDelta.y + hitDelta.z * hitDelta.z);
				const int damage = CalculateEstimatedDamage(hit.hitGroup, hitDistance);
				if (damage > 0)
				{
					int newHealth = g_Player[hit.playerIndex].iHealth - damage;
					if (newHealth < 0)
						newHealth = 0;
					g_Player[hit.playerIndex].iHealth = newHealth;
				}
			}
		}

		if (local && cvar.notifications_missed_shot_spread != 0.0f && hasShotArgs && g_Engine.pEventAPI &&
			DidSpreadCauseMiss(idx, vecSrc, effectiveDir, effectiveRight, effectiveUp, vecSpread, flDistance))
		{
			Toast::CreateStackable(3, "Missed shot due to spread");
		}

		// Calculate and trace the bullet path before calling the original function,
		// matching oxware's approach. The original mutates vecSrc during penetration
		// handling and restores prediction state on return.
		if ((captureLocal || captureEnemy) && hasShotArgs && g_Engine.pEfxAPI && g_Engine.pEventAPI)
		{
			// Trace the actual shot arguments passed by the engine. Silent aim,
			// nospread and weapon spread already affect vecDirShooting/vecSpread,
			// so the visual trace follows the real shot without modifying gameplay state.
			const Vector source(vecSrc);
			Vector impact = TraceBulletPath(vecSrc, effectiveDir, effectiveRight, effectiveUp, vecSpread, flDistance);

			// PM_TraceLine only reports world hits; clip the visual line at the
			// first enemy hitbox so headshots/body shots do not extend past the
			// target to the wall or ground behind them.
			const PlayerHitInfo hit = FindPlayerHit(source, impact, idx);
			if (hit.fraction < 1.0f)
			{
				impact = Vector(
					source.x + (impact.x - source.x) * hit.fraction,
					source.y + (impact.y - source.y) * hit.fraction,
					source.z + (impact.z - source.z) * hit.fraction);
			}

			beamStart = source;
			beamEnd = impact;
			haveBulletPath = true;

		}

		EV_HLDM_FireBullets_s(idx, forward, right, up, cShots, vecSrc, vecDirShooting, vecSpread, flDistance, iBulletType, iTracerFreq, tracerCount, iPenetration);

		if (!haveBulletPath)
			return;

		const int beamIndex = g_Engine.pEventAPI->EV_FindModelIndex("sprites/laserbeam.spr");
		if (beamIndex <= 0)
			return;

		if (!local && idx >= 1 && idx < 33)
			g_enemyHookActive[idx] = true;

		SpawnBeam(beamIndex, beamStart, beamEnd, local, idx);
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

	Sakura::Log::File("[bullet] EV_HLDM_FireBullets hook installed at 0x%08X", fireBulletsAddress);
	return true;
}

void BulletTrace::Local(struct usercmd_s* cmd)
{
	CaptureLocalShotAngles(cmd);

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

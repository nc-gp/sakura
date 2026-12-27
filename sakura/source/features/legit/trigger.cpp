#include "../../client.h"

int		Sakura::Triggerbot::iTargetTrigger;
bool	Sakura::Triggerbot::TriggerKeyStatus;

namespace
{
	usercmd_s g_OriginalCmd = {};
	bool g_OriginalCmdValid = false;

	float Dot(const float a[3], const float b[3])
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	int GetLocalEntityIndex()
	{
		if (g_Engine.GetLocalPlayer)
		{
			cl_entity_s* local = g_Engine.GetLocalPlayer();
			if (local)
				return local->index;
		}

		return pmove ? pmove->player_index + 1 : 0;
	}

	bool IsTriggerTargetAllowed(const int index)
	{
		if (index <= 0 || index >= 33)
			return false;

		if (!Sakura::Player::IsAlive(index))
			return false;

		if (!cvar.legit_trigger_team && g_Player[index].iTeam == g_Local.iTeam)
			return false;

		const int killState = IdHook::FirstKillPlayer[index];

		if (cvar.aim_id_mode == IDHOOK_ATTACK_ON)
			return killState == IDHOOK_PLAYER_ON;

		if (cvar.aim_id_mode == IDHOOK_ATTACK_ON_DONT_ATTACK_OFF)
			return killState != IDHOOK_PLAYER_OFF;

		return true;
	}

	// Exact ray vs rotated studio hitbox. Corners follow GetPlayerHitboxes():
	// 0=(min,min,min), 1=(min,max,min), 3=(max,min,min),
	// 4=(max,max,max), 6=(min,min,max).
	bool RayIntersectsHitbox(const playeraimhitbox_t& hitbox, const Vector& start, const Vector& direction, const float maxDistance, float& outDistance)
	{
		Vector p0 = hitbox.HitboxMulti[0];
		Vector p1 = hitbox.HitboxMulti[1];
		Vector p3 = hitbox.HitboxMulti[3];
		Vector p4 = hitbox.HitboxMulti[4];
		Vector p6 = hitbox.HitboxMulti[6];

		const float center[3] = {
			(p0.x + p4.x) * 0.5f,
			(p0.y + p4.y) * 0.5f,
			(p0.z + p4.z) * 0.5f
		};

		const float axisX[3] = { p3.x - p0.x, p3.y - p0.y, p3.z - p0.z };
		const float axisY[3] = { p1.x - p0.x, p1.y - p0.y, p1.z - p0.z };
		const float axisZ[3] = { p6.x - p0.x, p6.y - p0.y, p6.z - p0.z };

		float axes[3][3] = {
			{ axisX[0], axisX[1], axisX[2] },
			{ axisY[0], axisY[1], axisY[2] },
			{ axisZ[0], axisZ[1], axisZ[2] }
		};

		float half[3];
		for (int i = 0; i < 3; i++)
		{
			const float length = sqrtf(Dot(axes[i], axes[i]));
			if (length < 0.001f)
				return false;

			const float invLength = 1.0f / length;
			for (int c = 0; c < 3; c++)
				axes[i][c] *= invLength;
			half[i] = length * 0.5f;
		}

		const float origin[3] = { start.x, start.y, start.z };
		const float dir[3] = { direction.x, direction.y, direction.z };
		const float delta[3] = {
			origin[0] - center[0],
			origin[1] - center[1],
			origin[2] - center[2]
		};

		float tMin = 0.0f;
		float tMax = maxDistance;

		for (int i = 0; i < 3; i++)
		{
			const float o = Dot(delta, axes[i]);
			const float d = Dot(dir, axes[i]);

			if (fabsf(d) < 0.0001f)
			{
				if (o < -half[i] || o > half[i])
					return false;
				continue;
			}

			float t1 = (-half[i] - o) / d;
			float t2 = (half[i] - o) / d;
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
				return false;
		}

		if (tMin < 0.0f || tMin > maxDistance)
			return false;

		outDistance = tMin;
		return true;
	}

	int LookHit(const Vector& start, const Vector& direction, const int ignoreIndex)
	{
		if (!g_Engine.pEventAPI)
			return 0;

		Vector traceStart = start;
		Vector traceEnd = start + direction * 8192.0f;

		pmtrace_t tr = {};
		g_Engine.pEventAPI->EV_SetTraceHull(2);
		g_Engine.pEventAPI->EV_PlayerTrace(traceStart, traceEnd, PM_GLASS_IGNORE, ignoreIndex, &tr);

		const int hit = g_Engine.pEventAPI->EV_IndexFromTrace(&tr);
		if (hit <= 0 || hit >= 33 || hit == ignoreIndex)
			return 0;

		return hit;
	}

	bool IsHitPointValid(const int aimIndex, const Vector& vEye, const Vector& hitPoint, const int localIndex, const bool bypassTrace, const bool allowWallbang)
	{
		pmtrace_t tr = {};
		Vector traceStart = vEye;
		Vector traceEnd = hitPoint;
		g_Engine.pEventAPI->EV_SetTraceHull(2);

		if (bypassTrace)
		{
			g_Engine.pEventAPI->EV_PlayerTrace(traceStart, traceEnd, PM_WORLD_ONLY, localIndex, &tr);
			if (tr.fraction == 1.0f)
				return true;
		}
		else
		{
			g_Engine.pEventAPI->EV_PlayerTrace(traceStart, traceEnd, PM_GLASS_IGNORE, localIndex, &tr);
			if (g_Engine.pEventAPI->EV_IndexFromTrace(&tr) == aimIndex)
				return true;

			// A different player is blocking the shot; do not wallbang through them.
			if (g_Engine.pEventAPI->EV_IndexFromTrace(&tr) != 0)
				return false;
		}

		if (!allowWallbang || CurPenetration() <= 0)
			return false;

		const int damage = Sakura::Aimbot::FireBullets(vEye, hitPoint, CurDistance(), CurPenetration(), CurBulletType(), CurDamage(), CurWallPierce());
		return damage > 0;
	}

	int FindHitboxTarget(const Vector& vEye, const Vector& shotDirection, const int localIndex, const bool bypassTrace, const bool allowWallbang)
	{
		const int weaponId = g_Local.weapon.m_iWeaponID;
		int bestIndex = 0;
		float bestDistance = 8192.0f;

		for (playeraim_t& Aim : PlayerAim)
		{
			if (!IsTriggerTargetAllowed(Aim.index))
				continue;

			const int hitboxIndex = (int)cvar.legit[weaponId].trigger_hitbox;
			if (hitboxIndex < 0 || hitboxIndex >= (int)Aim.PlayerAimHitbox.size())
				continue;

			float hitDistance = 0.0f;
			if (!RayIntersectsHitbox(Aim.PlayerAimHitbox[hitboxIndex], vEye, shotDirection, bestDistance, hitDistance))
				continue;

			const Vector hitPoint = vEye + shotDirection * hitDistance;
			if (!IsHitPointValid(Aim.index, vEye, hitPoint, localIndex, bypassTrace, allowWallbang))
				continue;

			bestIndex = Aim.index;
			bestDistance = hitDistance;
		}

		return bestIndex;
	}
}

void Sakura::Triggerbot::CaptureOriginalCmd(const usercmd_s* cmd)
{
	if (!cmd)
		return;

	g_OriginalCmd = *cmd;
	g_OriginalCmdValid = true;
}

void Sakura::Triggerbot::Trigger(usercmd_s* cmd)
{
	if (!cmd)
		return;

	const int weaponId = g_Local.weapon.m_iWeaponID;

	if (!cvar.legit[weaponId].trigger_active || !IsCurWeaponGun())
		return;

	if (!TriggerKeyStatus && cvar.legit_trigger_key > 0 && cvar.legit_trigger_key < 255)
		return;

	if (cvar.legit_trigger_only_zoom && IsCurWeaponSniper() && !g_Local.bScoped)
		return;

	if (!pmove)
		return;

	iTargetTrigger = 0;

	const int localIndex = GetLocalEntityIndex();
	if (!localIndex)
		return;

	QAngle QAngles;
	if (g_OriginalCmdValid)
		QAngles.Init(g_OriginalCmd.viewangles[0], g_OriginalCmd.viewangles[1], 0.0f);
	else
	{
		g_Engine.GetViewAngles(QAngles);
		QAngles.z = 0.0f;
	}

	const float flAccuracy = cvar.legit[weaponId].trigger_accuracy;

	if (flAccuracy > 0.0f)
	{
		QAngles.x += g_Local.vPunchangle[0];
		QAngles.y += g_Local.vPunchangle[1];
		QAngles.z = 0.0f;
	}

	QAngles.Normalize();

	Vector vecForward, vecRight, vecUp;
	QAngles.AngleVectors(&vecForward, &vecRight, &vecUp);

	Vector vecShotDir;
	if (flAccuracy > 1.0f)
	{
		Vector vecRandom;
		GetSpreadXY(g_Local.weapon.random_seed, 1, vecRandom);
		vecShotDir = vecForward + (vecRight * vecRandom[0]) + (vecUp * vecRandom[1]);
		vecShotDir.Normalize();
	}
	else
	{
		vecShotDir = vecForward;
		vecShotDir.Normalize();
	}

	const Vector vEye = pmove->origin + pmove->view_ofs;
	const bool useHullTrace = cvar.legit_trigger_hull_trace != 0.0f && !cvar.bypass_trace_trigger;
	const bool allowWallbang = cvar.legit[weaponId].trigger_wall != 0.0f;

	if (useHullTrace)
	{
		const int hit = LookHit(vEye, vecShotDir, localIndex);
		if (hit > 0 && IsTriggerTargetAllowed(hit))
			iTargetTrigger = hit;
		else if (hit == 0 && allowWallbang)
			iTargetTrigger = FindHitboxTarget(vEye, vecShotDir, localIndex, false, true);
	}
	else
	{
		iTargetTrigger = FindHitboxTarget(vEye, vecShotDir, localIndex, cvar.bypass_trace_trigger != 0.0f, allowWallbang);
	}

	static bool s_hasFired = false;
	static DWORD s_burstResumeTime = 0;
	static int s_burstShots = 0;
	static int s_burstLimit = 0;
	static int s_lastTarget = 0;
	static int s_lastWeapon = -1;

	if (s_lastWeapon != weaponId)
	{
		s_lastWeapon = weaponId;
		s_hasFired = false;
		s_burstResumeTime = 0;
		s_burstShots = 0;
		s_burstLimit = 0;
		s_lastTarget = 0;
	}

	if (iTargetTrigger <= 0)
	{
		s_burstShots = 0;
		s_burstLimit = 0;
		s_lastTarget = 0;
		return;
	}

	if (s_lastTarget != iTargetTrigger || s_burstLimit <= 0)
	{
		s_lastTarget = iTargetTrigger;
		s_burstShots = 0;

		if (!cvar.legit[weaponId].trigger_shot_type)
			s_burstLimit = max(1, (int)cvar.legit[weaponId].trigger_shot_count);
		else
			s_burstLimit = 1 + rand() % max(1, (int)cvar.legit[weaponId].trigger_random_max);
	}

	const DWORD now = GetTickCount();
	if (s_hasFired && now < s_burstResumeTime)
		return;

	if (!CanAttack())
		return;

	cmd->buttons |= IN_ATTACK;
	s_hasFired = true;
	s_burstShots++;

	if (s_burstShots >= s_burstLimit)
	{
		s_burstShots = 0;
		s_burstLimit = 0;
		s_burstResumeTime = now + (DWORD)cvar.legit[weaponId].trigger_delay_shot;
	}
}

void Sakura::Triggerbot::DrawTarget(playeraim_t& Aim)
{
	Vector vEye = pmove->origin + pmove->view_ofs;

	bool bHitboxPointsVisible[8];

	for (size_t point = 0; point < 8; ++point)
	{
		pmtrace_t tr;

		int detect = 0;

		g_Engine.pEventAPI->EV_SetTraceHull(2);

		if (cvar.bypass_trace_trigger)
			g_Engine.pEventAPI->EV_PlayerTrace(vEye, Aim.PlayerAimHitbox[static_cast<size_t>(cvar.legit[g_Local.weapon.m_iWeaponID].trigger_hitbox)].HitboxMulti[point], PM_WORLD_ONLY, -1, &tr);
		else
			g_Engine.pEventAPI->EV_PlayerTrace(vEye, Aim.PlayerAimHitbox[static_cast<size_t>(cvar.legit[g_Local.weapon.m_iWeaponID].trigger_hitbox)].HitboxMulti[point], PM_GLASS_IGNORE, -1, &tr);

		detect = g_Engine.pEventAPI->EV_IndexFromTrace(&tr);

		if ((cvar.bypass_trace_trigger && tr.fraction == 1 && !detect) || (!cvar.bypass_trace_trigger && detect == Aim.index))
			bHitboxPointsVisible[point] = true;
		else
		{
			bHitboxPointsVisible[point] = false;

			int iOriginalPenetration = CurPenetration();

			if (iOriginalPenetration && cvar.legit[g_Local.weapon.m_iWeaponID].trigger_wall)
			{
				int iDamage = CurDamage();
				int iBulletType = CurBulletType();
				float flDistance = CurDistance();
				float flRangeModifier = CurWallPierce();

				int iCurrentDamage = Sakura::Aimbot::FireBullets(vEye, Aim.PlayerAimHitbox[static_cast<size_t>(cvar.legit[g_Local.weapon.m_iWeaponID].trigger_hitbox)].HitboxMulti[point], flDistance, iOriginalPenetration, iBulletType, iDamage, flRangeModifier);

				if (iCurrentDamage > 0)
					bHitboxPointsVisible[point] = true;
			}
		}
	}

	float CalcAnglesMin[2], CalcAnglesMax[2];
	for (size_t i = 0; i < 12; ++i)
	{
		if (bHitboxPointsVisible[SkeletonHitboxMatrix[i][0]] && bHitboxPointsVisible[SkeletonHitboxMatrix[i][1]])
		{
			if (WorldToScreen(Aim.PlayerAimHitbox[static_cast<size_t>(cvar.legit[g_Local.weapon.m_iWeaponID].trigger_hitbox)].HitboxMulti[SkeletonHitboxMatrix[i][0]], CalcAnglesMin) && WorldToScreen(Aim.PlayerAimHitbox[static_cast<size_t>(cvar.legit[g_Local.weapon.m_iWeaponID].trigger_hitbox)].HitboxMulti[SkeletonHitboxMatrix[i][1]], CalcAnglesMax))
				ImGui::GetCurrentWindow()->DrawList->AddLine({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, { IM_ROUND(CalcAnglesMax[0]), IM_ROUND(CalcAnglesMax[1]) }, Sakura::Colors::Green());
		}
	}
}

void Sakura::Triggerbot::Draw()
{
	if (!cvar.legit[g_Local.weapon.m_iWeaponID].trigger_active || !IsCurWeaponGun() || !Sakura::Player::Local::IsAlive())
		return;

	if (!cvar.legit_trigger_draw_aim || !iTargetTrigger)
		return;

	for (playeraim_t& Aim : PlayerAim)
	{
		if (Aim.index != iTargetTrigger)
			continue;

		DrawTarget(Aim);
	}
}

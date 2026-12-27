#include "../../client.h"

int		Sakura::Triggerbot::iTargetTrigger;
bool	Sakura::Triggerbot::TriggerKeyStatus;

namespace
{
	usercmd_s g_OriginalCmd = {};
	bool g_OriginalCmdValid = false;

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

		for (playeraim_t& Aim : Sakura::Frame().PlayerAim)
		{
			if (!IsTriggerTargetAllowed(Aim.index))
				continue;

			const int hitboxIndex = (int)cvar.legit[weaponId].trigger_hitbox;
			if (hitboxIndex < 0 || hitboxIndex >= (int)Aim.PlayerAimHitbox.size())
				continue;

			float hitDistance = 0.0f;
			if (!Sakura::Aimbot::RayIntersectsHitbox(Aim.PlayerAimHitbox[hitboxIndex], vEye, shotDirection, bestDistance, hitDistance))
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

	for (playeraim_t& Aim : Sakura::Frame().PlayerAim)
	{
		if (Aim.index != iTargetTrigger)
			continue;

		DrawTarget(Aim);
	}
}

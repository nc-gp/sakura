#include "../client.h"

namespace
{
	float Dot3D(const float a[3], const float b[3])
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}
}

std::vector<playeraim_t> PlayerAim;
std::vector<playeraimlegit_t> PlayerAimLegit;

DWORD dwReactionTime;

float Sakura::Aimbot::m_flCurrentFOV;

float Sakura::Aimbot::AngleBetween(Vector v1, Vector v2)
{
	Vector v4 = v2.Normalized();
	Vector v3 = v1.Normalized();

	float dot = DotProduct(v3, v4);

	if (dot > 1.0f)
		dot = 1.0f;
	else if (dot < -1.0f)
		dot = -1.0f;

	return acos(dot) * static_cast<float>(180.0 / M_PI);
}

bool Sakura::Aimbot::IsBoxIntersectingRay(const Vector& boxMin, const Vector& boxMax, const Vector& origin, const Vector& delta)
{
	ASSERT(boxMin[0] <= boxMax[0]);
	ASSERT(boxMin[1] <= boxMax[1]);
	ASSERT(boxMin[2] <= boxMax[2]);

	float tmin = -FLT_MAX;
	float tmax = FLT_MAX;

	for (unsigned int i = 0; i < 3; ++i)
	{
		if (fabs(delta[i]) < 1e-8)
		{
			if ((origin[i] < boxMin[i]) || (origin[i] > boxMax[i]))
				return false;

			continue;
		}

		float invDelta = 1.0f / delta[i];
		float t1 = (boxMin[i] - origin[i]) * invDelta;
		float t2 = (boxMax[i] - origin[i]) * invDelta;
		if (t1 > t2)
		{
			float temp = t1;
			t1 = t2;
			t2 = temp;
		}
		if (t1 > tmin)
			tmin = t1;
		if (t2 < tmax)
			tmax = t2;
		if (tmin > tmax)
			return false;
		if (tmax < 0)
			return false;
	}

	return true;
}


bool Sakura::Aimbot::RayIntersectsHitbox(const playeraimhitbox_t& hitbox, const Vector& start, const Vector& direction, const float maxDistance, float& outDistance)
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
		const float length = sqrtf(Dot3D(axes[i], axes[i]));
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
		const float o = Dot3D(delta, axes[i]);
		const float d = Dot3D(dir, axes[i]);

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

void Sakura::Aimbot::UTIL_TextureHit(Vector vecSrc, Vector vecEnd, Vector vecDir, int ignore, pmtrace_t& tr)
{
	if (vecSrc[0] == vecEnd[0] && vecSrc[1] == vecEnd[1] && vecSrc[2] == vecEnd[2])
	{
		memset(&tr, NULL, sizeof(pmtrace_t));

		tr.endpos = vecEnd;
		tr.fraction = 1.0f;
		return;
	}

	g_Engine.pEventAPI->EV_SetTraceHull(2);
	g_Engine.pEventAPI->EV_PlayerTrace(vecSrc, vecEnd, PM_GLASS_IGNORE, ignore, &tr);

	if (tr.fraction == 0 && tr.startsolid && !tr.allsolid)
	{
		Vector vecTmp = vecSrc;

		while (!tr.allsolid && tr.fraction == 0.f)
		{
			vecTmp = vecTmp + vecDir;

			g_Engine.pEventAPI->EV_SetTraceHull(2);
			g_Engine.pEventAPI->EV_PlayerTrace(vecTmp, vecEnd, PM_WORLD_ONLY, ignore, &tr);
		}

		if (!tr.allsolid && tr.fraction != 1.0f)
		{
			vecTmp = vecEnd - vecSrc;

			float Length1 = vecTmp.Length();

			vecTmp = tr.endpos - vecSrc;

			float Length2 = vecTmp.Length();

			tr.fraction = Length1 / Length2;
			tr.startsolid = 1;
		}
	}

	if (tr.allsolid)
		tr.fraction = 1.0f;
}

int Sakura::Aimbot::FireBullets(Vector start, Vector end, float flDistance, int iOriginalPenetration, int iBulletType, int iDamage, float flRangeModifier)
{
	Vector vecSrc, vecEnd, vecDir, vecTmp;
	int iPenetration = iOriginalPenetration + 1;
	int iPenetrationPower;
	int iCurrentDamage = iDamage;
	float flPenetrationDistance;
	float flCurrentDistance;

	pmtrace_t tr;
	vecSrc = start;
	vecEnd = end;

	switch (iBulletType)
	{
	case BULLET_PLAYER_9MM:
		iPenetrationPower = 21;
		flPenetrationDistance = 800;
		break;
	case BULLET_PLAYER_45ACP:
		iPenetrationPower = 15;
		flPenetrationDistance = 500;
		break;
	case BULLET_PLAYER_50AE:
		iPenetrationPower = 30;
		flPenetrationDistance = 1000;
		break;
	case BULLET_PLAYER_762MM:
		iPenetrationPower = 39;
		flPenetrationDistance = 5000;
		break;
	case BULLET_PLAYER_556MM:
		iPenetrationPower = 35;
		flPenetrationDistance = 4000;
		break;
	case BULLET_PLAYER_338MAG:
		iPenetrationPower = 45;
		flPenetrationDistance = 8000;
		break;
	case BULLET_PLAYER_57MM:
		iPenetrationPower = 30;
		flPenetrationDistance = 2000;
		break;
	case BULLET_PLAYER_357SIG:
		iPenetrationPower = 25;
		flPenetrationDistance = 800;
		break;
	default:
		iPenetrationPower = 0;
		flPenetrationDistance = 0;
		break;
	}

	vecDir = vecEnd - vecSrc;

	float Length = vecDir.Length();

	vecDir /= Length;

	vecEnd = vecDir * flDistance + vecSrc;

	float flDamageModifier = 0.5;

	while (iPenetration)
	{
		UTIL_TextureHit(vecSrc, vecEnd, vecDir, -1, tr);

		char cTextureType = Sakura::Texture::GetTextureType(&tr, vecSrc, vecEnd);

		switch (cTextureType)
		{
		case CHAR_TEX_CONCRETE:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.25);
			break;
		case CHAR_TEX_GRATE:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.5);
			flDamageModifier = 0.4;
			break;
		case CHAR_TEX_METAL:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.15);
			flDamageModifier = 0.2;
			break;
		case CHAR_TEX_COMPUTER:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.4);
			flDamageModifier = 0.45;
			break;
		case CHAR_TEX_TILE:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.65);
			flDamageModifier = 0.3;
			break;
		case CHAR_TEX_VENT:
			iPenetrationPower = static_cast<int>(iPenetrationPower * 0.5);
			flDamageModifier = 0.45;
			break;
		case CHAR_TEX_WOOD:
			flDamageModifier = 0.6;
			break;
		default:
			break;
		}

		if (tr.fraction != 1.0)
		{
			iPenetration--;

			vecTmp = tr.endpos - start;

			float tmplen = vecTmp.Length();

			if (tmplen >= Length)
			{
				vecTmp = end - vecSrc;

				float Length1 = vecTmp.Length();

				vecTmp = vecEnd - vecSrc;

				float Length2 = vecTmp.Length();

				tr.fraction = Length1 / Length2;

				flCurrentDistance = flDistance * tr.fraction;

				iCurrentDamage = static_cast<int>(iCurrentDamage * pow(flRangeModifier, flCurrentDistance / 500));

				return iCurrentDamage;
			}

			flCurrentDistance = flDistance * tr.fraction;

			iCurrentDamage = static_cast<int>(iCurrentDamage * pow(flRangeModifier, flCurrentDistance / 500));

			if (flCurrentDistance > flPenetrationDistance)
				iPenetration = 0;

			if (iPenetration)
			{
				vecSrc = static_cast<float>(iPenetrationPower) * vecDir + tr.endpos;

				flDistance = static_cast<float>((flDistance - flCurrentDistance) * 0.5);

				vecEnd = vecDir * flDistance + vecSrc;

				flCurrentDistance = static_cast<float>(iCurrentDamage);

				iCurrentDamage = static_cast<int>(flCurrentDistance * flDamageModifier);
			}
			else
			{
				vecSrc = 42 * vecDir + tr.endpos;

				flDistance = static_cast<float>((flDistance - flCurrentDistance) * 0.75);

				vecEnd = vecDir * flDistance + vecSrc;

				iCurrentDamage = static_cast<int>(iCurrentDamage * 0.75);
			}
		}
		else iPenetration = 0;
	}
	return 0;
}

void Sakura::Aimbot::Logic(usercmd_s* cmd)
{
	Sakura::Triggerbot::CaptureOriginalCmd(cmd);
	Sakura::Triggerbot::iTargetTrigger = 0;
	Sakura::Aimbot::Legit::iTargetLegit = 0;
	Sakura::Knifebot::iTargetKnife = 0;
	Sakura::Aimbot::Rage::iTargetRage = 0;

	if (GetTickCount() - HudRedraw <= 100)
	{
		if (cvar.rage_active)
		{
			Sakura::Aimbot::Rage::Aim(cmd);
			return;
		}

		Sakura::Aimbot::Legit::Aim(cmd);
		Sakura::Triggerbot::Trigger(cmd);
		Sakura::Knifebot::Knife(cmd);
	}
}

void Sakura::Aimbot::Draws()
{
	if (cvar.rage_active)
	{
		Sakura::Aimbot::Rage::Draw();
		return;
	}

	if (cvar.legit[g_Local.weapon.m_iWeaponID].active)
		Sakura::Aimbot::Legit::Draw();
	else
		Sakura::Triggerbot::Draw();

	Sakura::Knifebot::Draw();
}

void ContinueFire(usercmd_s* cmd) // auto pistol
{
	if (cvar.rage_active && cmd->buttons & IN_ATTACK && IsCurWeaponPistol() && !g_Local.weapon.m_iInReload)
	{
		static bool bFire = false;

		if (CanAttack() && bFire)
		{
			cmd->buttons |= IN_ATTACK;
			bFire = false;
		}
		else if (!bFire)
		{
			cmd->buttons &= ~IN_ATTACK;
			bFire = true;
		}
	}
}
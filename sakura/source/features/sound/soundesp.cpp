#include "../../client.h"

namespace
{
	constexpr DWORD kSoundRingLifetimeMs = 900;
	constexpr DWORD kSoundBoxLifetimeMs = 300;
	constexpr DWORD kHitSoundDedupeMs = 50;

	enum class HitSoundType
	{
		None,
		Flesh,
		Kevlar,
		Helmet,
		Headshot,
		Death
	};

	bool Contains(const char* text, const char* needle)
	{
		return strstr(text, needle) != nullptr;
	}

	bool IsRelevantPlayerSound(const char* soundFile)
	{
		if (!Contains(soundFile, "player"))
			return false;

		return !Contains(soundFile, "pl_shell")
			&& !Contains(soundFile, "ric")
			&& !Contains(soundFile, "glass")
			&& !Contains(soundFile, "debris");
	}

	HitSoundType ClassifyHitSound(const char* soundFile)
	{
		if (Contains(soundFile, "bhit_helmet"))
			return HitSoundType::Helmet;
		if (Contains(soundFile, "headshot"))
			return HitSoundType::Headshot;
		if (Contains(soundFile, "bhit_kevlar"))
			return HitSoundType::Kevlar;
		if (Contains(soundFile, "bhit_flesh"))
			return HitSoundType::Flesh;
		if (Contains(soundFile, "die") || Contains(soundFile, "death"))
			return HitSoundType::Death;
		return HitSoundType::None;
	}

	int EstimateHitDamage(const HitSoundType type, const Vector& soundOrigin)
	{
		if (type == HitSoundType::None || type == HitSoundType::Death)
			return 0;

		if (!Sakura::Player::Local::IsAlive() || !IsCurWeaponGun())
			return 0;

		const int weaponDamage = CurDamage();
		if (weaponDamage <= 0)
			return 0;

		float damage = static_cast<float>(weaponDamage);
		const float rangeModifier = CurWallPierce();
		if (pmove && rangeModifier > 0.0f && rangeModifier < 1.0f)
		{
			const Vector eye = pmove->origin + pmove->view_ofs;
			const float distance = (soundOrigin - eye).Length();
			damage *= powf(rangeModifier, distance / 500.0f);
		}

		switch (type)
		{
		case HitSoundType::Helmet:
			damage *= 2.0f; // headshot x4 reduced by armor
			break;
		case HitSoundType::Headshot:
			damage *= 4.0f;
			break;
		case HitSoundType::Kevlar:
			damage *= 0.5f;
			break;
		case HitSoundType::Flesh:
		default:
			break;
		}

		const int rounded = static_cast<int>(damage + 0.5f);
		return rounded > 0 ? rounded : 1;
	}

	void ApplySoundHealth(const int entid, const HitSoundType type, const Vector& origin, const DWORD now)
	{
		static DWORD lastHitTick[33] = {};

		if (entid <= 0 || entid >= 33)
			return;

		if (pmove && entid == pmove->player_index + 1)
			return;

		if (type == HitSoundType::Death)
		{
			g_Player[entid].iHealth = 0;
			return;
		}

		const bool alive = g_Player[entid].bAliveInScoreTab != 0;
		if (type == HitSoundType::None || (g_Player[entid].iHealth <= 0 && !alive))
			return;

		// CS emits a second pain sound for non-lethal hits; treat it as one hit.
		if (now - lastHitTick[entid] < kHitSoundDedupeMs)
			return;
		lastHitTick[entid] = now;

		const int damage = EstimateHitDamage(type, origin);
		if (damage <= 0)
			return;

		const int newHealth = g_Player[entid].iHealth - damage;
		// Health is estimated from hit sounds, so an alive player must never be
		// shown or tracked as 0 HP until the game actually marks them dead.
		// If the estimate overshoots, the real health is unknown: flag it so the
		// overlay shows '?' instead of a false exact number.
		if (alive && newHealth < 1)
			g_Player[entid].healthUncertain = true;
		const int minHealth = alive ? 1 : 0;
		g_Player[entid].iHealth = newHealth > minHealth ? newHealth : minHealth;
	}

	void DrawSoundRing(const Vector& origin, const DWORD timestamp, const DWORD now, const ImRGBA& color)
	{
		const DWORD age = now - timestamp;
		if (age > kSoundRingLifetimeMs)
			return;

		const int segments = cvar.visual_sound_steps_segments > 2 ? static_cast<int>(cvar.visual_sound_steps_segments) : 3;
		const float step = static_cast<float>(M_PI * 2.0 / segments);
		const float life = 1.0f - static_cast<float>(age) / static_cast<float>(kSoundRingLifetimeMs);
		const float radius = cvar.visual_sound_steps_radius * life;
		if (radius <= 0.0f)
			return;

		const Vector position(origin.x, origin.y, origin.z - 36.0f);
		for (int i = 0; i < segments; ++i)
		{
			const float startAngle = step * i;
			const float endAngle = startAngle + step;
			const Vector pointStart(radius * cosf(startAngle) + position.x, radius * sinf(startAngle) + position.y, position.z);
			const Vector pointEnd(radius * cosf(endAngle) + position.x, radius * sinf(endAngle) + position.y, position.z);

			float screenStart[2], screenEnd[2];
			if (WorldToScreen(pointStart, screenStart) && WorldToScreen(pointEnd, screenEnd))
			{
				ImGui::GetCurrentWindow()->DrawList->AddLine(
					{ IM_ROUND(screenStart[0]), IM_ROUND(screenStart[1]) },
					{ IM_ROUND(screenEnd[0]), IM_ROUND(screenEnd[1]) },
					ImColor(color.r, color.g, color.b, color.a),
					cvar.visual_sound_steps_segment_thickness);
			}
		}
	}

	void DrawSoundBox(const Vector& origin, const DWORD timestamp, const DWORD now, const ImRGBA& color, const int playerIndex)
	{
		if (now - timestamp > kSoundBoxLifetimeMs)
			return;

		const Vector pointTop(origin.x, origin.y, origin.z + 10.0f);
		const Vector pointBottom(origin.x, origin.y, origin.z - 10.0f);
		float screenTop[2], screenBottom[2];

		if (!WorldToScreen(pointTop, screenTop) || !WorldToScreen(pointBottom, screenBottom))
			return;

		const float h = screenTop[1] - screenBottom[1];
		if (h <= 0.0f)
			return;

		const float w = h;
		const float x = screenTop[0] - (w / 2.0f);
		const float y = screenTop[1];

		Sakura::Esp::Player::DrawBox(x, y, w, h, color);
		if (playerIndex > 0)
		{
			Sakura::Esp::Player::DrawHealth(playerIndex, x, y, h);
			Sakura::Esp::Player::DrawName(playerIndex, x + (w / 2.0f), y);
			Sakura::Esp::Player::DrawVip(playerIndex, x + w, y);
		}
	}
}

std::deque<player_sound_no_index_t> Sound_No_Index;
std::deque<player_sound_index_t> Sound_Index;

float Sakura::Esp::realDynamicSoundVolume;

void Sakura::Esp::ChangeDynamicSoundVolume(float newVolume)
{
	realDynamicSoundVolume = newVolume;
}

void Sakura::Esp::DynamicSound(int entid, DWORD entchannel, char* szSoundFile, float* fOrigin, float fVolume, float fAttenuation, int iTimeOff, int iPitch)
{
	realDynamicSoundVolume = fVolume;

	if (!szSoundFile || !fOrigin)
		return;

	const DWORD now = GetTickCount();
	const Vector origin(fOrigin[0], fOrigin[1], fOrigin[2]);

	if (cvar.misc_fire_sounds && Contains(szSoundFile, "weapons"))
	{
		realDynamicSoundVolume = cvar.misc_fire_sounds_volume / 100.0f;
		iPitch = static_cast<int>(cvar.misc_fire_sounds_pitch);
	}

	if (IsRelevantPlayerSound(szSoundFile))
	{
		const HitSoundType hitType = ClassifyHitSound(szSoundFile);
		if (hitType != HitSoundType::None)
			ApplySoundHealth(entid, hitType, origin, now);

		if (entid > 0 && entid < 33)
		{
			if (cvar.visual_sound_steps)
			{
				player_sound_index_t soundIndex;
				soundIndex.index = entid;
				soundIndex.origin = origin;
				soundIndex.timestamp = now;
				Sound_Index.push_back(soundIndex);
			}
		}
		else if (cvar.visual_sound_steps)
		{
			player_sound_no_index_t soundNoIndex;
			soundNoIndex.origin = origin;
			soundNoIndex.timestamp = now;
			Sound_No_Index.push_back(soundNoIndex);
		}
	}

	Sakura::Lua::Dispatch(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_DYNAMICSOUND, entid, std::string(szSoundFile), realDynamicSoundVolume, origin);

	PreS_DynamicSound_s(entid, entchannel, szSoundFile, fOrigin, realDynamicSoundVolume, fAttenuation, iTimeOff, iPitch);
}

void Sakura::Esp::DrawSoundIndex()
{
	if (!cvar.visual_sound_steps || !pmove)
		return;

	const DWORD now = GetTickCount();
	cl_entity_s* localEnt = g_Engine.GetEntityByIndex(pmove->player_index + 1);

	for (const player_sound_index_t& soundIndex : Sound_Index)
	{
		if (now - soundIndex.timestamp > kSoundRingLifetimeMs)
			continue;

		cl_entity_s* ent = g_Engine.GetEntityByIndex(soundIndex.index);
		if (!ent)
			continue;

		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[soundIndex.index] != 1)
			continue;

		if ((!cvar.visual_visual_team && g_Player[soundIndex.index].iTeam == g_Local.iTeam) ||
			ent->index == pmove->player_index + 1)
			continue;

		const ImRGBA soundColor = Sakura::Color::GetCustomizedTeamColor(soundIndex.index, cvar.visual_sound_steps_color_tt, cvar.visual_sound_steps_color_ct);
		DrawSoundRing(soundIndex.origin, soundIndex.timestamp, now, soundColor);

		if (localEnt && ent->curstate.messagenum == localEnt->curstate.messagenum)
			continue;

		DrawSoundBox(soundIndex.origin, soundIndex.timestamp, now, soundColor, soundIndex.index);
	}
}

void Sakura::Esp::DrawSoundNoIndex()
{
	if (!cvar.visual_sound_steps)
		return;

	const DWORD now = GetTickCount();
	const ImRGBA soundColor = Sakura::Color::GetCustomizedColor(cvar.visual_sound_steps_color);

	for (const player_sound_no_index_t& soundNoIndex : Sound_No_Index)
	{
		if (now - soundNoIndex.timestamp > kSoundRingLifetimeMs)
			continue;

		DrawSoundRing(soundNoIndex.origin, soundNoIndex.timestamp, now, soundColor);
		DrawSoundBox(soundNoIndex.origin, soundNoIndex.timestamp, now, soundColor, 0);
	}
}

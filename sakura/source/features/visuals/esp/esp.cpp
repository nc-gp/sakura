#include "../../../client.h"


namespace
{
	constexpr double kHealthTrailHoldTime = 0.25;
	constexpr double kHealthTrailDrainSpeed = 80.0;

	double g_healthTrail[33] = {};
	double g_healthTrailDelayUntil[33] = {};
	double g_healthTrailLastTime[33] = {};
	int g_healthLastTarget[33] = {};
	bool g_healthInitialized[33] = {};
}

void Rect(Vector2D Pos, Vector2D Size, ImU32 color)
{
	ImGui::GetCurrentWindow()->DrawList->AddRect({ Pos.x, Pos.y }, { Pos.x + Size.x, Pos.y + Size.y }, color);
}

void Corners(Vector2D Pos, Vector2D Size, ImU32 color)
{
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y }, { Pos.x + (Size.x / 4), Pos.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y }, { Pos.x, Pos.y + (Size.x / 4) }, color);

	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y + Size.y }, { Pos.x + (Size.x / 4), Pos.y + Size.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y + Size.y }, { Pos.x, Pos.y + Size.y - (Size.x / 4) }, color);

	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y }, { Pos.x + Size.x - (Size.x / 4), Pos.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y }, { Pos.x + Size.x, Pos.y + (Size.x / 4) }, color);

	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y + Size.y }, { Pos.x + Size.x - (Size.x / 4), Pos.y + Size.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y + Size.y }, { Pos.x + Size.x, Pos.y + Size.y - (Size.x / 4) }, color);
}

void Brackets(Vector2D Pos, Vector2D Size, ImU32 color)
{
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y }, { Pos.x, Pos.y + Size.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y }, { Pos.x + (Size.x / 4), Pos.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x, Pos.y + Size.y }, { Pos.x + (Size.x / 4), Pos.y + Size.y }, color);

	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y }, { Pos.x + Size.x, Pos.y + Size.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y }, { Pos.x + Size.x - (Size.x / 4), Pos.y }, color);
	ImGui::GetCurrentWindow()->DrawList->AddLine({ Pos.x + Size.x, Pos.y + Size.y }, { Pos.x + Size.x - (Size.x / 4), Pos.y + Size.y }, color);
}

void FadeUp(Vector2D Pos, Vector2D Size, ImU32 color)
{
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;

	// whole pixels keep the 1 px lines sharp
	const float x = floorf(Pos.x), y = floorf(Pos.y);
	const float r = floorf(Pos.x + Size.x), b = floorf(Pos.y + Size.y);

	const ImU32 clear = color & ~IM_COL32_A_MASK;    // same color, alpha 0
	const ImU32 black = color & IM_COL32_A_MASK;     // black, same alpha
	const ImU32 blackClear = IM_COL32(0, 0, 0, 0);

	// outline first
	for (const float sx : { x, r - 1.f })
		dl->AddRectFilledMultiColor({ sx - 1.f, y }, { sx + 2.f, b }, blackClear, blackClear, black, black);
	dl->AddRectFilled({ x - 1.f, b - 2.f }, { r + 1.f, b + 1.f }, black);

	// color on top
	for (const float sx : { x, r - 1.f })
		dl->AddRectFilledMultiColor({ sx, y }, { sx + 1.f, b }, clear, clear, color, color);
	dl->AddRectFilled({ x, b - 1.f }, { r, b }, color);
}

void Sakura::Esp::Player::DrawBox(const float x, const float y, const float w, const float h, const ImRGBA color)
{
	if (!cvar.visual_box)
		return;

	if (cvar.visual_box_fill > 0) ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ x, y }, { x + w, y + h }, ImColor(color.r, color.g, color.b, cvar.visual_box_fill / 100.f));

	switch ((int)cvar.visual_box_type)
	{
	case 0:
		Rect({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 1:
		Corners({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 2:
		Brackets({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 3:
		FadeUp({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	}
}

void Sakura::Esp::Player::ResetHealth(const int index)
{
	if (index <= 0 || index >= 33)
		return;

	double health = g_Player[index].iHealth;
	if (health < 0.0)
		health = 0.0;
	else if (health > 100.0)
		health = 100.0;

	const double now = client_state ? client_state->time : 0.0;
	g_healthTrail[index] = health;
	g_healthTrailDelayUntil[index] = now;
	g_healthTrailLastTime[index] = now;
	g_healthLastTarget[index] = static_cast<int>(health);
	g_healthInitialized[index] = true;
}

void Sakura::Esp::Player::DrawHealth(const int index, const float x, const float y, const float h)
{
	if (!cvar.visual_health || index <= 0 || index >= 33)
		return;

	if (!g_healthInitialized[index])
		ResetHealth(index);

	const bool alive = Sakura::Player::IsAlive(index);
	const bool uncertain = alive && g_Player[index].healthUncertain;
	int targetHealth = g_Player[index].iHealth;
	// Estimated health can undershoot while the player is still alive; an alive
	// player always has at least 1 HP.
	const int minHealth = alive ? 1 : 0;
	if (targetHealth < minHealth)
		targetHealth = minHealth;
	else if (targetHealth > 100)
		targetHealth = 100;

	const double now = client_state ? client_state->time : 0.0;
	double& trail = g_healthTrail[index];

	if (targetHealth >= trail)
	{
		trail = targetHealth;
		g_healthTrailDelayUntil[index] = now;
	}
	else if (targetHealth < g_healthLastTarget[index])
	{
		// New damage: hold the lost health briefly, then let the trail drain.
		g_healthTrailDelayUntil[index] = now + kHealthTrailHoldTime;
	}

	if (targetHealth < trail && now >= g_healthTrailDelayUntil[index])
	{
		const double dt = now - g_healthTrailLastTime[index];
		if (dt > 0.0)
		{
			const double drain = kHealthTrailDrainSpeed * (dt > 0.25 ? 0.25 : dt);
			trail -= drain;
			if (trail < targetHealth)
				trail = targetHealth;
		}
	}

	g_healthTrailLastTime[index] = now;
	g_healthLastTarget[index] = targetHealth;

	const float pct = static_cast<float>(targetHealth) / 100.0f;
	const float trailPct = static_cast<float>(trail) / 100.0f;
	float colorR = 1.0f;
	float colorG = 0.20f;
	float colorB = 0.20f;
	if (pct >= 0.5f)
	{
		const float t = (pct - 0.5f) * 2.0f;
		colorR = 1.0f + (0.35f - 1.0f) * t;
		colorG = 0.82f + (0.95f - 0.82f) * t;
		colorB = 0.25f + (0.45f - 0.25f) * t;
	}
	else
	{
		const float t = pct * 2.0f;
		colorR = 1.0f;
		colorG = 0.20f + (0.82f - 0.20f) * t;
		colorB = 0.20f + (0.25f - 0.20f) * t;
	}

	ImDrawList* drawList = ImGui::GetCurrentWindow()->DrawList;
	const float barLeft = x - 8.0f;
	const float barRight = x - 4.0f;

	// dark track with a thin outline
	drawList->AddRectFilled({ barLeft - 1.0f, y - 1.0f }, { barRight + 1.0f, y + h + 1.0f }, ImColor(0.0f, 0.0f, 0.0f, 1.0f));
	drawList->AddRectFilled({ barLeft, y }, { barRight, y + h }, ImColor(0.08f, 0.07f, 0.10f, 1.0f));

	if (uncertain)
	{
		const char* unknownHealth = "?";
		const ImVec2 textSize = ImGui::CalcTextSize(unknownHealth);
		const float textX = x - 10.0f - textSize.x;
		const float textY = y + h * 0.5f - textSize.y * 0.5f;
		drawList->AddText({ textX + 1.0f, textY + 1.0f }, ImColor(0.0f, 0.0f, 0.0f, 1.0f), unknownHealth);
		drawList->AddText({ textX, textY }, ImColor(1.0f, 0.82f, 0.40f, 1.0f), unknownHealth);
		return;
	}

	const float fillHeight = h * pct;
	const float trailHeight = h * trailPct;
	if (trailHeight > fillHeight + 0.5f)
		drawList->AddRectFilled({ barLeft, y + h - trailHeight }, { barRight, y + h - fillHeight }, ImColor(1.0f, 0.78f, 0.45f, 0.85f));

	if (fillHeight > 0.0f)
		drawList->AddRectFilled({ barLeft, y + h - fillHeight }, { barRight, y + h }, ImColor(colorR, colorG, colorB, 1.0f));

	if (targetHealth < 100)
	{
		char healthString[16];
		snprintf(healthString, sizeof(healthString), "%d", targetHealth);
		const ImVec2 textSize = ImGui::CalcTextSize(healthString);
		const float textX = x - 10.0f - textSize.x;
		float textY = y + h - fillHeight - textSize.y * 0.5f;
		if (textY < y)
			textY = y;
		else if (textY > y + h - textSize.y)
			textY = y + h - textSize.y;

		drawList->AddText({ textX + 1.0f, textY + 1.0f }, ImColor(0.0f, 0.0f, 0.0f, 1.0f), healthString);
		drawList->AddText({ textX, textY }, ImColor(1.0f, 1.0f, 1.0f, 1.0f), healthString);
	}
}

void Sakura::Esp::Player::DrawVip(const int index, const float x, const float y)
{
	if (!cvar.visual_vip || !g_Player[index].bVip)
		return;

	float label_size = ImGui::CalcTextSize("VIP", NULL, true).x / 2.0f;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y }, ImColor(1.f, 1.f, 0.f, 1.f), "VIP");
}

void Sakura::Esp::Player::DrawReload(const int index, const int sequence, const float x, const float y)
{
	int seqinfo = Cstrike_SequenceInfo[sequence];

	if (!cvar.visual_reload_bar || seqinfo != 2)
		return;

	float label_size = ImGui::CalcTextSize("Reloading", NULL, true).x / 2.0f;
	float y2 = cvar.visual_vip && g_Player[index].bVip ? 8.0f : 0.0f;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y + y2 }, ImColor(0.f, 1.f, 0.f, 1.f), "Reloading");
}

void Sakura::Esp::Player::DrawName(const int index, const float x, const float y)
{
	if (!cvar.visual_name)
		return;

	player_info_s* player = g_Studio.PlayerInfo(index - 1);

	if (!player || !(lstrlenA(player->name) > 0))
		return;

	float label_size = ImGui::CalcTextSize(player->name, NULL, true).x / 2.0f;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y - 16 }, ImColor(1.f, 1.f, 1.f, 1.f), player->name);
}

void Sakura::Esp::Player::DrawWeapon(const int weaponId, const float x, const float y)
{
	model_s* mdl = g_Studio.GetModelByIndex(weaponId);

	if (!cvar.visual_weapon || !mdl)
		return;

	char weapon[256];
	Sakura::Strings::getfilename(mdl->name, weapon, sizeof(weapon));
	const char* label = (strlen(weapon) > 2) ? weapon + 2 : weapon;

	float label_size = ImGui::CalcTextSize(label, NULL, true).x / 2.0f;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y }, ImColor(1.f, 1.f, 1.f, 1.f), label);
}

void Sakura::Esp::Player::DrawModel(const char* model, const float x, const float y)
{
	if (!cvar.visual_model)
		return;

	float label_size = ImGui::CalcTextSize(model, NULL, true).x / 2.0f;
	float y2 = cvar.visual_weapon ? 8.0f : 0.0f;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y + y2 }, ImColor(1.f, 1.f, 1.f, 1.f), model);
}

bool bCalcScreen(const playeresp_t& Esp, float& x, float& y, float& w, float& h, float& xo, float& yo)
{
	if (cvar.visual_box_static)
	{
		cl_entity_s* ent = g_Engine.GetEntityByIndex(Esp.index);
		if (!ent || !ent->player)
			return false;

		const bool ducked = ent->curstate.usehull == 1;
		const float halfWidth = 16.0f;
		const float halfHeight = ducked ? 18.0f : 36.0f;
		const Vector origin = ent->origin;

		float vOrigin[2];
		if (!WorldToScreen(origin, vOrigin))
			return false;

		xo = IM_ROUND(vOrigin[0]);
		yo = IM_ROUND(vOrigin[1]);

		float x0 = vOrigin[0], x1 = vOrigin[0], y0 = vOrigin[1], y1 = vOrigin[1];
		for (int ix = 0; ix < 2; ix++)
		{
			for (int iy = 0; iy < 2; iy++)
			{
				for (int iz = 0; iz < 2; iz++)
				{
					Vector corner(
						origin.x + (ix ? halfWidth : -halfWidth),
						origin.y + (iy ? halfWidth : -halfWidth),
						origin.z + (iz ? halfHeight : -halfHeight));

					float vCorner[2];
					if (WorldToScreen(corner, vCorner))
					{
						x0 = min(x0, vCorner[0]);
						x1 = max(x1, vCorner[0]);
						y0 = min(y0, vCorner[1]);
						y1 = max(y1, vCorner[1]);
					}
				}
			}
		}

		x = IM_ROUND(x0);
		y = IM_ROUND(y0);
		w = IM_ROUND(x1) - IM_ROUND(x0) + 1;
		h = IM_ROUND(y1) - IM_ROUND(y0) + 1;
		return true;
	}

	float vOrigin[2];
	if (WorldToScreen(Esp.origin, vOrigin))
	{
		xo = IM_ROUND(vOrigin[0]);
		yo = IM_ROUND(vOrigin[1]);
		float x0 = vOrigin[0], x1 = vOrigin[0], y0 = vOrigin[1], y1 = vOrigin[1];
		for (const esphitbox_t& Hitbox : Esp.PlayerEspHitbox)
		{
			for (unsigned int i = 0; i < 8; i++)
			{
				float vHitbox[2];
				if (WorldToScreen(Hitbox.HitboxMulti[i], vHitbox))
				{
					x0 = min(x0, vHitbox[0]);
					x1 = max(x1, vHitbox[0]);
					y0 = min(y0, vHitbox[1]);
					y1 = max(y1, vHitbox[1]);
				}
			}
		}
		x = IM_ROUND(x0);
		y = IM_ROUND(y0);
		w = IM_ROUND(x1) - IM_ROUND(x0) + 1;
		h = IM_ROUND(y1) - IM_ROUND(y0) + 1;
		return true;
	}
	return false;
}

void Sakura::Esp::Player::Draw()
{
	for (const playeresp_t& Esp : Sakura::Frame().PlayerEsp)
	{
		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[Esp.index] == IDHOOK_PLAYER_OFF)
			continue;

		if (!cvar.visual_visual_team && g_Player[Esp.index].iTeam == g_Local.iTeam)
			continue;

		if (!Sakura::Player::IsAlive(Esp.index))
			continue;

		ImRGBA boxColor = Sakura::Color::GetCustomizedTeamColor(Esp.index, cvar.visual_box_color_tt, cvar.visual_box_color_ct,
			cvar.rainbow_box_tt, cvar.rainbow_box_ct);

		float x, y, w, h, xo, yo;

		if (bCalcScreen(Esp, x, y, w, h, xo, yo))
		{
			DrawBox(x, y, w, h, boxColor);
			DrawHealth(Esp.index, x, y, h);
			DrawReload(Esp.index, Esp.sequence, xo + w, y);
			DrawName(Esp.index, x + (w / 2), y);
			DrawModel(Esp.model, x + (w / 2), y + h);
			DrawWeapon(Esp.weaponmodel, x + (w / 2), y + h);
			DrawVip(Esp.index, x + w, y);
		}
	}
}

void Sakura::Esp::World::DrawBox(const float x, const float y, const float w, const float h)
{
	if (!cvar.visual_box_world) return;

	ImRGBA color = Sakura::Color::GetCustomizedColor(cvar.visual_box_world_color, cvar.rainbow_world_box);

	if (cvar.visual_box_world_fill > 0) ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ x, y }, { x + w, y + h }, ImColor(color.r, color.g, color.b, cvar.visual_box_world_fill / 100.f));

	switch ((int)cvar.visual_box_world_type)
	{
	case 0:
		Rect({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Rect({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 1:
		Corners({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Corners({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 2:
		Brackets({ x - 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x - 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x + 1, y - 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x + 1, y + 1 }, { w, h }, ImColor(0.f, 0.f, 0.f, color.a));
		Brackets({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	case 3:
		FadeUp({ x, y }, { w, h }, ImColor(color.r, color.g, color.b, color.a));
		break;
	}
}

void Sakura::Esp::World::DrawName(const int index, const float x, const float y, const ImU32 color)
{
	if (index < 1 || index > g_Engine.GetMaxClients())
		return;

	if (!cvar.visual_name_world)
		return;

	player_info_s* player = g_Studio.PlayerInfo(index - 1);

	if (!player || !(lstrlenA(player->name) > 0)) 
		return;

	float label_size = ImGui::CalcTextSize(player->name, NULL, true).x / 2;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y }, color, player->name);

	return;
}

void Sakura::Esp::World::DrawModel(const char* name, const float x, const float y, const ImU32 white)
{
	if (!cvar.visual_model_world)
		return;

	char world[256];
	Sakura::Strings::getfilename(name, world, sizeof(world));
	const char* label = (strlen(world) > 2) ? world + 2 : world;

	float label_size = ImGui::CalcTextSize(label, NULL, true).x / 2;
	ImGui::GetCurrentWindow()->DrawList->AddText({ x - label_size, y - 16 }, white, label);
}

bool bCalcScreenWorld(const worldesp_t& Esp, float& x, float& y, float& w, float& h, float& xo, float& yo)
{
	float vOrigin[2];
	if (WorldToScreen(Esp.origin, vOrigin))
	{
		xo = IM_ROUND(vOrigin[0]);
		yo = IM_ROUND(vOrigin[1]);
		float x0 = vOrigin[0], x1 = vOrigin[0], y0 = vOrigin[1], y1 = vOrigin[1];
		for (const esphitbox_t& Hitbox : Esp.WorldEspHitbox)
		{
			for (unsigned int i = 0; i < 8; i++)
			{
				float vHitbox[2];
				if (WorldToScreen(Hitbox.HitboxMulti[i], vHitbox))
				{
					x0 = min(x0, vHitbox[0]);
					x1 = max(x1, vHitbox[0]);
					y0 = min(y0, vHitbox[1]);
					y1 = max(y1, vHitbox[1]);
				}
			}
		}
		x = IM_ROUND(x0);
		y = IM_ROUND(y0);
		w = IM_ROUND(x1) - IM_ROUND(x0) + 1;
		h = IM_ROUND(y1) - IM_ROUND(y0) + 1;
		return true;
	}
	return false;
}

void Sakura::Esp::World::Draw()
{
	for (const worldesp_t& Esp : Sakura::Frame().WorldEsp)
	{
		if (!strstr(Esp.name, "w_"))
			continue;

		float x, y, w, h, xo, yo;
		if (bCalcScreenWorld(Esp, x, y, w, h, xo, yo))
		{
			ImU32 teamColor = g_Player[Esp.index].iTeam == 1 ? Sakura::Color::Red() : Sakura::Color::Blue();

			DrawBox(x, y, w, h);
			DrawName(Esp.index, x + (w / 2), y + h, teamColor);
			DrawModel(Esp.name, x + (w / 2), y, Sakura::Color::White());
		}
	}
}
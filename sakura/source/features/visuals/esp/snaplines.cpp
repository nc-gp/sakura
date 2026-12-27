#include "../../../client.h"

void Snaplines::Draw(cl_entity_s* ent)
{
	if (ent && ent->player && Sakura::Player::Local::IsAlive() && cvar.visual_lines && Sakura::Player::IsAlive(ent->index) && Sakura::ScreenShot::IsVisuals())
	{
		if (ent == &g_Player[ent->index].playerHistory || ent == &g_Player[ent->index].playerDeathMark[0] || ent == &g_Player[ent->index].playerDeathMark[1])
			return;

		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[ent->index] == IDHOOK_PLAYER_OFF)
			return;

		if (!cvar.visual_visual_team && g_Player[ent->index].iTeam == g_Local.iTeam)
			return;

		ImRGBA snaplineColor = Sakura::Color::GetCustomizedTeamColor(ent->index, cvar.visual_lines_color_tt, cvar.visual_lines_color_ct, cvar.rainbow_snaplines_tt, cvar.rainbow_snaplines_ct);

		Vector localOffsets = cvar.visual_chase_cam ? (pmove->origin + pmove->view_ofs + Vector(0, 0, 10)) : pmove->origin;
		Vector enemyOffsets = cvar.visual_chase_cam ? g_Player[ent->index].vEye : ent->origin;

		glDisable(GL_TEXTURE_2D);
		glEnable(GL_BLEND);
		glEnable(GL_LINE_SMOOTH);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glLineWidth(cvar.visual_lines_thickness);
		glColor4f(snaplineColor.r, snaplineColor.g, snaplineColor.b, snaplineColor.a);
		glBegin(GL_LINES);
		glVertex3fv(localOffsets);
		glVertex3fv(enemyOffsets);
		glEnd();
		glEnable(GL_TEXTURE_2D);
		glDisable(GL_BLEND);
		glDisable(GL_LINE_SMOOTH);
	}
}

void Snaplines::DrawOffscreen()
{
	if (!cvar.visual_lines || !cvar.visual_lines_offscreen || !pmove || !Sakura::Player::Local::IsAlive() || !Sakura::ScreenShot::IsVisuals())
		return;

	const ImVec2 display = ImGui::GetIO().DisplaySize;
	if (display.x < 2.0f || display.y < 2.0f)
		return;

	Vector viewAngles;
	g_Engine.GetViewAngles(viewAngles);
	float forward[3] = {}, right[3] = {}, up[3] = {};
	g_Engine.pfnAngleVectors(viewAngles, forward, right, up);

	const Vector eye = pmove->origin + pmove->view_ofs;
	const ImVec2 center(display.x * 0.5f, display.y * 0.5f);
	const float maxRadius = ImMin(display.x, display.y) * 0.42f;
	const float radius = ImClamp(cvar.visual_lines_offscreen_radius, 20.0f, maxRadius);
	const float arrowSize = ImClamp(cvar.visual_lines_offscreen_size, 4.0f, 40.0f);
	const int maxClients = g_Engine.GetMaxClients();

	for (int index = 1; index <= maxClients; ++index)
	{
		if (!Sakura::Player::IsAlive(index))
			continue;

		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[index] == IDHOOK_PLAYER_OFF)
			continue;

		if (g_Player[index].iHealth <= 0 || g_Player[index].deathMark)
			continue;

		if (g_Player[index].iTeam != TEAM_TT && g_Player[index].iTeam != TEAM_CT)
			continue;

		if (!cvar.visual_visual_team && g_Player[index].iTeam == g_Local.iTeam)
			continue;

		cl_entity_s* ent = g_Engine.GetEntityByIndex(index);
		if (!ent || !ent->player || !ent->model)
			continue;

		const Vector target = ent->origin;
		float screen[2] = {};
		if (WorldToScreen(target, screen) &&
			screen[0] >= 0.0f && screen[1] >= 0.0f &&
			screen[0] <= display.x && screen[1] <= display.y)
			continue;

		const Vector toTarget = target - eye;
		float dirX = toTarget.x * right[0] + toTarget.y * right[1] + toTarget.z * right[2];
		float dirY = -(toTarget.x * up[0] + toTarget.y * up[1] + toTarget.z * up[2]);
		const float length = sqrtf(dirX * dirX + dirY * dirY);
		if (length < 0.001f)
		{
			dirX = 0.0f;
			dirY = 1.0f;
		}
		else
		{
			dirX /= length;
			dirY /= length;
		}

		const ImRGBA snapColor = Sakura::Color::GetCustomizedTeamColor(index, cvar.visual_lines_color_tt, cvar.visual_lines_color_ct, cvar.rainbow_snaplines_tt, cvar.rainbow_snaplines_ct);
		const ImU32 color = ImGui::GetColorU32(ImVec4(snapColor.r, snapColor.g, snapColor.b, snapColor.a));
		const ImU32 outlineColor = ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, snapColor.a));

		const float tipX = center.x + dirX * (radius + arrowSize);
		const float tipY = center.y + dirY * (radius + arrowSize);
		const float baseX = center.x + dirX * radius;
		const float baseY = center.y + dirY * radius;
		const float perpX = -dirY;
		const float perpY = dirX;
		const float halfWidth = arrowSize * 0.65f;

		const ImVec2 tip(tipX, tipY);
		const ImVec2 arrowLeft(baseX + perpX * halfWidth, baseY + perpY * halfWidth);
		const ImVec2 arrowRight(baseX - perpX * halfWidth, baseY - perpY * halfWidth);
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddTriangleFilled(tip, arrowLeft, arrowRight, color);
		drawList->AddTriangle(tip, arrowLeft, arrowRight, outlineColor, 1.25f);
	}
}
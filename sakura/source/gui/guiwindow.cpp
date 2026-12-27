#include "../client.h"

bool WorldToScreen(const float* pflOrigin, float* pflVecScreen)
{
	if (!pmove)
		return false;

	const Vector vOrigin(pflOrigin[0], pflOrigin[1], pflOrigin[2]);
	const Vector vEye = pmove->origin + pmove->view_ofs;
	Vector vForward = g_Local.vPostForward;

	if (vForward.IsZero())
	{
		if (!client_state)
			return false;

		float forward[3] = {}, right[3] = {}, up[3] = {};

		g_Engine.pfnAngleVectors((float*)client_state->viewangles, forward, right, up);

		vForward = Vector(forward[0], forward[1], forward[2]);
	}

	// points behind the view would be projected mirrored onto the screen
	if (DotProduct(vOrigin - vEye, vForward) <= 0.0f)
		return false;

	float origin[3] = { pflOrigin[0], pflOrigin[1], pflOrigin[2] };
	int iResult = g_Engine.pTriAPI->WorldToScreen(origin, pflVecScreen);
	if (pflVecScreen[0] < 1.5f && pflVecScreen[1] < 1.5f && pflVecScreen[0] > -1.5f && pflVecScreen[1] > -1.5f && !iResult)
	{
		pflVecScreen[0] = pflVecScreen[0] * (ImGui::GetIO().DisplaySize.x / 2) + (ImGui::GetIO().DisplaySize.x / 2);
		pflVecScreen[1] = -pflVecScreen[1] * (ImGui::GetIO().DisplaySize.y / 2) + (ImGui::GetIO().DisplaySize.y / 2);
		return true;
	}
	return false;
}

void ScreenToWorld(float* screen, float* world)
{
	screen[0] = (screen[0] - (ImGui::GetIO().DisplaySize.x / 2)) / (ImGui::GetIO().DisplaySize.x / 2);
	screen[1] = -(screen[1] - (ImGui::GetIO().DisplaySize.y / 2)) / (ImGui::GetIO().DisplaySize.y / 2);
	g_Engine.pTriAPI->ScreenToWorld(screen, world);
}

void DrawFullScreenWindow()
{
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0, 0 });
	ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);
	ImGui::Begin("fullscreen_sakura", reinterpret_cast<bool*>(true), ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoInputs);
	{
		DrawRouteLine();
		Sakura::Esp::World::DrawSkeleton();
		Sakura::Esp::World::Draw();
		Sakura::Esp::DrawSoundNoIndex();
		Sakura::Esp::DrawSoundIndex();
		Sakura::Esp::Player::DrawSkeleton();
		Sakura::Esp::Player::Draw();
		Snaplines::DrawOffscreen();
		DrawTraceGrenade();
		DrawWeaponName();
		Sakura::Aimbot::Draws();

		Sakura::Lua::Dispatch(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_RENDERING_BACKGROUND);

		DrawCrossHair();
		Sakura::Scope::Draw();
		Sakura::FOVS::Aimbot();
		Sakura::FOVS::PerfectSilent();
		Sakura::FOVS::Spread();

		ImGui::PushFont(Sakura::Menu::Fonts::defaultFont);
		Toast::Render();
		ImGui::PopFont();
	}
	ImGui::End();
	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor();
}
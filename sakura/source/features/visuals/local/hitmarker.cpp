#include "../../../client.h"

namespace
{
	struct HitMarkerState
	{
		int damage = 0;
		int hitGroup = 0;
		uint64_t startTime = 0;
		bool active = false;
	};

	HitMarkerState g_hitMarker;
	constexpr uint64_t kHitMarkerDurationMs = 650;
}

void Hitmarker::AddHit(const int damage, const int hitGroup)
{
	if (damage <= 0)
		return;

	g_hitMarker.damage = damage;
	g_hitMarker.hitGroup = hitGroup;
	g_hitMarker.startTime = GetTickCount64();
	g_hitMarker.active = true;
}

void Hitmarker::Draw()
{
	if (!cvar.visual_hitmarker || !g_hitMarker.active)
		return;

	const uint64_t now = GetTickCount64();
	if (!g_hitMarker.startTime || now - g_hitMarker.startTime > kHitMarkerDurationMs)
	{
		g_hitMarker.active = false;
		return;
	}

	if (!Sakura::ScreenShot::IsVisuals())
		return;

	const float progress = static_cast<float>(now - g_hitMarker.startTime) / static_cast<float>(kHitMarkerDurationMs);
	const float alpha = progress < 1.0f ? (1.0f - progress) : 0.0f;

	const ImRGBA hitColor = Sakura::Colors::GetCustomizedColor(cvar.visual_hitmarker_color);
	const ImColor markerColor(hitColor.r, hitColor.g, hitColor.b, hitColor.a * alpha);
	const ImU32 shadowColor = ImColor(0.0f, 0.0f, 0.0f, alpha * 0.55f);
	const ImU32 lineColor = static_cast<ImU32>(markerColor);

	ImDrawList* drawList = ImGui::GetCurrentWindow()->DrawList;
	const ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
	const float inner = 4.0f + progress * 1.5f;
	const float outer = 11.0f + progress * 3.0f;

	for (int sx = -1; sx <= 1; sx += 2)
	{
		for (int sy = -1; sy <= 1; sy += 2)
		{
			const ImVec2 p0(center.x + sx * inner, center.y + sy * inner);
			const ImVec2 p1(center.x + sx * outer, center.y + sy * outer);
			drawList->AddLine(p0, p1, shadowColor, 4.0f);
		}
	}
	for (int sx = -1; sx <= 1; sx += 2)
	{
		for (int sy = -1; sy <= 1; sy += 2)
		{
			const ImVec2 p0(center.x + sx * inner, center.y + sy * inner);
			const ImVec2 p1(center.x + sx * outer, center.y + sy * outer);
			drawList->AddLine(p0, p1, lineColor, 2.2f);
		}
	}

	char damageBuffer[32];
	snprintf(damageBuffer, sizeof(damageBuffer), "%d", g_hitMarker.damage);

	ImFont* font = Sakura::Menu::Fonts::titleTabFont;
	if (!font)
		font = Sakura::Menu::Fonts::defaultFont;
	if (!font)
		font = ImGui::GetFont();
	if (!font)
		return;

	const float fontSize = font->FontSize > 0.0f ? font->FontSize : ImGui::GetFontSize();
	const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, damageBuffer);
	const ImVec2 textPos(center.x - textSize.x * 0.5f, center.y + 18.0f - progress * 8.0f - textSize.y * 0.5f);

	drawList->AddText(font, fontSize, { textPos.x + 1.0f, textPos.y + 1.0f }, shadowColor, damageBuffer);
	drawList->AddText(font, fontSize, textPos, ImColor(hitColor.r, hitColor.g, hitColor.b, alpha), damageBuffer);
}

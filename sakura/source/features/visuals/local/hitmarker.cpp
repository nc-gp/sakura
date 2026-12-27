#include "../../../client.h"

namespace
{
	struct HitMarkerFlash
	{
		int hitGroup = 0;
		uint64_t startTime = 0;
		bool active = false;
	};

	struct DamagePopup
	{
		int damage = 0;
		uint64_t startTime = 0;
		float offsetX = 0.0f;
		float offsetY = 0.0f;
		float driftX = 0.0f;
	};

	HitMarkerFlash g_hitMarker;
	std::vector<DamagePopup> g_damagePopups;
	constexpr size_t kMaxDamagePopups = 24;

	float RandomRange(const float minValue, const float maxValue)
	{
		const float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
		return minValue + (maxValue - minValue) * t;
	}
}

void Hitmarker::AddHit(const int damage, const int hitGroup)
{
	const uint64_t now = GetTickCount64();

	if (cvar.visual_hitmarker != 0.0f)
	{
		g_hitMarker.hitGroup = hitGroup;
		g_hitMarker.startTime = now;
		g_hitMarker.active = true;
	}

	if (cvar.visual_hitmarker_damage != 0.0f && damage > 0)
	{
		const float spread = ImClamp(cvar.visual_hitmarker_spread, 0.0f, 200.0f);
		const float angle = RandomRange(0.0f, 6.2831853f);
		const float radius = spread * sqrtf(RandomRange(0.0f, 1.0f));

		DamagePopup popup;
		popup.damage = damage;
		popup.startTime = now;
		popup.offsetX = cosf(angle) * radius;
		popup.offsetY = sinf(angle) * radius;
		popup.driftX = RandomRange(-6.0f, 6.0f);

		if (g_damagePopups.size() >= kMaxDamagePopups)
			g_damagePopups.erase(g_damagePopups.begin());
		g_damagePopups.push_back(popup);
	}
}

void Hitmarker::Draw()
{
	if ((cvar.visual_hitmarker == 0.0f && cvar.visual_hitmarker_damage == 0.0f) || !Sakura::ScreenShot::IsVisuals())
		return;

	const uint64_t now = GetTickCount64();
	const float duration = cvar.visual_hitmarker_duration > 1.0f ? cvar.visual_hitmarker_duration : 1.0f;
	const uint64_t durationMs = static_cast<uint64_t>(duration);
	if (durationMs == 0)
		return;

	ImDrawList* drawList = ImGui::GetCurrentWindow()->DrawList;
	const ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);

	if (cvar.visual_hitmarker != 0.0f && g_hitMarker.active)
	{
		if (!g_hitMarker.startTime || now - g_hitMarker.startTime >= durationMs)
		{
			g_hitMarker.active = false;
		}
		else
		{
			const float progress = static_cast<float>(now - g_hitMarker.startTime) / static_cast<float>(durationMs);
			const float alpha = progress < 1.0f ? (1.0f - progress) : 0.0f;
			const ImRGBA hitColor = Sakura::Colors::GetCustomizedColor(cvar.visual_hitmarker_color);
			const ImColor markerColor(hitColor.r, hitColor.g, hitColor.b, hitColor.a * alpha);
			const ImU32 shadowColor = ImColor(0.0f, 0.0f, 0.0f, alpha * 0.55f);
			const ImU32 lineColor = static_cast<ImU32>(markerColor);

			const float size = ImClamp(cvar.visual_hitmarker_size, 4.0f, 24.0f);
			const float thickness = ImClamp(cvar.visual_hitmarker_thickness, 0.5f, 5.0f);
			const float outer = size * (1.0f + progress * 0.25f);
			const float inner = outer * 0.36f;

			for (int sx = -1; sx <= 1; sx += 2)
			{
				for (int sy = -1; sy <= 1; sy += 2)
				{
					const ImVec2 p0(center.x + sx * inner, center.y + sy * inner);
					const ImVec2 p1(center.x + sx * outer, center.y + sy * outer);
					drawList->AddLine(p0, p1, shadowColor, thickness + 1.8f);
				}
			}
			for (int sx = -1; sx <= 1; sx += 2)
			{
				for (int sy = -1; sy <= 1; sy += 2)
				{
					const ImVec2 p0(center.x + sx * inner, center.y + sy * inner);
					const ImVec2 p1(center.x + sx * outer, center.y + sy * outer);
					drawList->AddLine(p0, p1, lineColor, thickness);
				}
			}
		}
	}

	if (cvar.visual_hitmarker_damage != 0.0f)
	{
		const ImRGBA damageColor = Sakura::Colors::GetCustomizedColor(cvar.visual_hitmarker_damage_color);
		ImFont* font = Sakura::Menu::Fonts::titleTabFont;
		if (!font)
			font = Sakura::Menu::Fonts::defaultFont;
		if (!font)
			font = ImGui::GetFont();

		for (auto it = g_damagePopups.begin(); it != g_damagePopups.end();)
		{
			if (!it->startTime || now - it->startTime >= durationMs)
			{
				it = g_damagePopups.erase(it);
				continue;
			}

			if (font)
			{
				const float progress = static_cast<float>(now - it->startTime) / static_cast<float>(durationMs);
				const float alpha = progress < 0.7f ? 1.0f : ImClamp((1.0f - progress) / 0.3f, 0.0f, 1.0f);
				const float ease = 1.0f - (1.0f - progress) * (1.0f - progress);
				const float fontSize = ImClamp(cvar.visual_hitmarker_damage_size, 8.0f, 48.0f) * (1.0f + (1.0f - progress) * 0.18f);

				char damageBuffer[32];
				snprintf(damageBuffer, sizeof(damageBuffer), "%d", it->damage);
				const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, damageBuffer);

				const float x = center.x + it->offsetX + it->driftX * progress - textSize.x * 0.5f;
				const float y = center.y + it->offsetY - cvar.visual_hitmarker_float * ease - textSize.y * 0.5f;

				drawList->AddText(font, fontSize, { x + 1.0f, y + 1.0f }, ImColor(0.0f, 0.0f, 0.0f, alpha * 0.55f), damageBuffer);
				drawList->AddText(font, fontSize, { x, y }, ImColor(damageColor.r, damageColor.g, damageColor.b, damageColor.a * alpha), damageBuffer);
			}

			++it;
		}
	}
}

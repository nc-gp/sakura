#include "../../imgui/imgui.h"
#include "../source/fonts/font.h"
#include "../source/sakura_theme.h"

#include "menu.h"
#include "injector.h"

#include <windows.h>
#include <tlhelp32.h>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_map>

namespace
{
	namespace Theme = Sakura::Theme;

	ImFont* titleFont = nullptr;
	ImFont* uiFont = nullptr;

	bool autoClose = false;
	bool autoInject = false;
	bool autoInjectDone = false;

	char modulePath[MAX_PATH];
	char moduleName[32];
	char statusText[64];
	ImVec4 statusColor = Theme::TextDim;

	PROCESS_INFORMATION processInfo;

	ImVec4 Alpha(const ImVec4& color, const float alpha)
	{
		return ImVec4(color.x, color.y, color.z, color.w * alpha);
	}

	ImVec4 Lerp(const ImVec4& from, const ImVec4& to, const float amount)
	{
		return ImVec4(
			from.x + (to.x - from.x) * amount,
			from.y + (to.y - from.y) * amount,
			from.z + (to.z - from.z) * amount,
			from.w + (to.w - from.w) * amount);
	}

	// Same easing used by the in-game menu so both windows feel identical.
	float AnimApproach(const float current, const float target, const float speed)
	{
		float dt = ImGui::GetIO().DeltaTime;

		if (dt > 0.05f)
			dt = 0.05f;

		const float k = 1.0f - expf(-speed * dt);
		float value = current + (target - current) * k;

		if (fabsf(target - value) < 0.0006f)
			value = target;

		return value;
	}

	float EaseOutCubic(float t)
	{
		if (t < 0.0f)
			t = 0.0f;
		if (t > 1.0f)
			t = 1.0f;

		const float u = 1.0f - t;
		return 1.0f - u * u * u;
	}

	ImVec2 TextSize(ImFont* font, const char* text)
	{
		if (font)
			return font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text);

		return ImGui::CalcTextSize(text);
	}

	void Text(ImDrawList* drawList, ImFont* font, const ImVec2 position, const ImVec4& color, const char* text)
	{
		const ImU32 col = ImGui::GetColorU32(color);

		if (font)
			drawList->AddText(font, font->FontSize, position, col, text);
		else
			drawList->AddText(position, col, text);
	}

	void SetStatus(const char* text, const ImVec4& color)
	{
		snprintf(statusText, sizeof(statusText), "%s", text);
		statusColor = color;
	}

	bool IsGameRunning()
	{
		static bool running = false;
		static ULONGLONG lastCheck = 0;

		const ULONGLONG now = GetTickCount64();

		if (now - lastCheck < 1000)
			return running;

		lastCheck = now;
		running = false;

		HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

		if (snapshot == INVALID_HANDLE_VALUE)
			return false;

		PROCESSENTRY32 entry = {};
		entry.dwSize = sizeof(entry);

		if (Process32First(snapshot, &entry))
		{
			do
			{
				if (!_stricmp(entry.szExeFile, "hl.exe"))
				{
					running = true;
					break;
				}
			} while (Process32Next(snapshot, &entry));
		}

		CloseHandle(snapshot);

		return running;
	}

	struct ToggleState
	{
		float value = 0.0f;
		float hover = 0.0f;
	};

	void Toggle(const char* label, bool* value, const float width, const float alpha)
	{
		ImGui::PushID(label);

		const ImVec2 position = ImGui::GetCursorScreenPos();

		ImGui::InvisibleButton("##row", ImVec2(width, 26.0f));

		if (ImGui::IsItemClicked())
			*value = !*value;

		const bool hovered = ImGui::IsItemHovered();

		static std::unordered_map<const void*, ToggleState> states;

		ToggleState& state = states[value];

		state.value = AnimApproach(state.value, *value ? 1.0f : 0.0f, 20.0f);
		state.hover = AnimApproach(state.hover, hovered ? 1.0f : 0.0f, 16.0f);

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		if (state.hover > 0.001f)
			drawList->AddRectFilled(position, ImVec2(position.x + width, position.y + 26.0f),
				ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.03f * state.hover * alpha)), 6.0f);

		const ImVec4 labelColor = Lerp(Theme::TextDim, Theme::Text, state.hover);
		Text(drawList, uiFont, ImVec2(position.x + 8.0f, position.y + 5.0f), Alpha(labelColor, alpha), label);

		const ImVec2 trackPos(position.x + width - 40.0f, position.y + 4.0f);
		const ImVec2 trackEnd(trackPos.x + 40.0f, trackPos.y + 18.0f);

		ImVec4 trackColor = Lerp(Theme::SwitchOff, Theme::Accent, state.value);

		if (state.hover > 0.001f)
			trackColor = Lerp(trackColor, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.06f * state.hover);

		drawList->AddRectFilled(trackPos, trackEnd, ImGui::GetColorU32(Alpha(trackColor, alpha)), 9.0f);

		const float knobX = trackPos.x + 9.0f + (trackEnd.x - 9.0f - (trackPos.x + 9.0f)) * state.value;
		const ImVec2 knobCenter(knobX, trackPos.y + 9.0f);

		if (state.value > 0.01f)
			drawList->AddCircleFilled(knobCenter, 10.5f,
				ImGui::GetColorU32(Alpha(Theme::Accent, 0.14f * state.value * alpha)), 20);

		drawList->AddCircleFilled(knobCenter, 6.5f, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, alpha)), 16);

		ImGui::PopID();
	}

	void DrawFlower(ImDrawList* drawList, const ImVec2 center, const float radius, const float petalRadius,
		const float rotation, const float scale, const float alpha)
	{
		const ImU32 petal = ImGui::GetColorU32(Alpha(Theme::Accent, alpha));
		const float r = radius * scale;
		const float pr = petalRadius * scale;

		for (int i = 0; i < 8; ++i)
		{
			const float angle = rotation + (float)i * (3.14159265f / 4.0f);

			drawList->AddCircleFilled(
				ImVec2(center.x + cosf(angle) * r, center.y + sinf(angle) * r),
				pr, petal, 24);
		}

		drawList->AddCircleFilled(center, pr * 0.78f, ImGui::GetColorU32(Alpha(Theme::BackgroundTop, alpha)), 24);
	}
}

void Sakura::Init()
{
	snprintf(moduleName, sizeof(moduleName), "sakura.dll");
	SetStatus("", Theme::TextDim);
}

void Sakura::InitStyles()
{
	ImGuiStyle& style = ImGui::GetStyle();

	style.WindowPadding = ImVec2(0, 0);
	style.WindowBorderSize = 0;
	style.FrameBorderSize = 0;
	style.ScrollbarSize = 0;

	ImGuiIO& io = ImGui::GetIO();

	titleFont = io.Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 34.0f);
	uiFont = io.Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 15.0f);
}

void Sakura::Inject()
{
	bool moduleExists = true;
	bool processExists = true;

	GetModuleFileNameA(NULL, modulePath, MAX_PATH);

	char* index = strrchr(modulePath, '\\');

	if (index)
		modulePath[index - modulePath + 1] = 0;

	strcat_s(modulePath, MAX_PATH, moduleName);

	WIN32_FIND_DATAA findData;

	if (FindFirstFileA(modulePath, &findData) == INVALID_HANDLE_VALUE)
	{
		SetStatus("sakura.dll is missing!", Theme::Error);
		moduleExists = false;
	}

	if (Injector::GetProcessInfo("hl.exe", &processInfo) == false && moduleExists)
	{
		SetStatus("hl.exe is missing!", Theme::Warning);
		processExists = false;
	}

	if (moduleExists && processExists && Injector::InjectModule("hl.exe", modulePath) == true)
	{
		SetStatus("Injected!", Theme::Success);

		if (autoClose)
			exit(0);
	}
}

void Sakura::Menu::Draw()
{
	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);

	ImGui::Begin("##sakura_injector", nullptr,
		ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);

	ImDrawList* drawList = ImGui::GetWindowDrawList();

	const ImVec2 position = ImGui::GetWindowPos();
	const ImVec2 size = ImGui::GetWindowSize();
	const float centerX = position.x + size.x * 0.5f;

	// startup fade + slide, mirroring the in-game menu open animation
	static float appear = 0.0f;

	appear = AnimApproach(appear, 1.0f, 16.0f);

	if (1.0f - appear < 0.002f)
		appear = 1.0f;

	const float alpha = appear;
	const float openEase = EaseOutCubic(appear);
	const float slideY = (1.0f - openEase) * 14.0f;

	// background
	drawList->AddRectFilledMultiColor(position, ImVec2(position.x + size.x, position.y + size.y),
		ImGui::GetColorU32(Alpha(Theme::BackgroundTop, alpha)), ImGui::GetColorU32(Alpha(Theme::BackgroundTop, alpha)),
		ImGui::GetColorU32(Alpha(Theme::BackgroundBottom, alpha)), ImGui::GetColorU32(Alpha(Theme::BackgroundBottom, alpha)));

	// close button
	const ImVec2 closeCenter(position.x + size.x - 26.0f, position.y + 26.0f);

	ImGui::SetCursorScreenPos(ImVec2(closeCenter.x - 12.0f, closeCenter.y - 12.0f));

	if (ImGui::InvisibleButton("##close", ImVec2(24.0f, 24.0f)))
		PostQuitMessage(0);

	static float closeHover = 0.0f;

	closeHover = AnimApproach(closeHover, ImGui::IsItemHovered() ? 1.0f : 0.0f, 16.0f);

	const ImVec4 closeColor = Lerp(Theme::TextDim, Theme::Accent, closeHover);

	drawList->AddLine(ImVec2(closeCenter.x - 6.5f, closeCenter.y - 6.5f), ImVec2(closeCenter.x + 6.5f, closeCenter.y + 6.5f), ImGui::GetColorU32(Alpha(closeColor, alpha)), 2.0f);
	drawList->AddLine(ImVec2(closeCenter.x + 6.5f, closeCenter.y - 6.5f), ImVec2(closeCenter.x - 6.5f, closeCenter.y + 6.5f), ImGui::GetColorU32(Alpha(closeColor, alpha)), 2.0f);

	// logo + title
	const float flowerRotation = (1.0f - openEase) * 1.5f;
	const float flowerScale = 0.82f + 0.18f * openEase;

	DrawFlower(drawList, ImVec2(centerX, position.y + 74.0f + slideY), 20.0f, 13.0f, flowerRotation, flowerScale, alpha);

	const char* title = "Sakura";
	const ImVec2 titleSize = TextSize(titleFont, title);

	Text(drawList, titleFont, ImVec2(centerX - titleSize.x * 0.5f, position.y + 110.0f + slideY), Alpha(Theme::Text, alpha), title);

	const char* subtitle = "Counter-Strike 1.6, v1.104";
	const ImVec2 subtitleSize = TextSize(uiFont, subtitle);

	Text(drawList, uiFont, ImVec2(centerX - subtitleSize.x * 0.5f, position.y + 158.0f + slideY), Alpha(Theme::TextDim, alpha), subtitle);

	// status card
	const ImVec2 cardMin(position.x + 30.0f, position.y + 200.0f + slideY);
	const ImVec2 cardMax(position.x + size.x - 30.0f, cardMin.y + 96.0f);

	drawList->AddRectFilled(cardMin, cardMax, ImGui::GetColorU32(Alpha(Theme::Panel, alpha)), 12.0f);

	const bool gameRunning = IsGameRunning();

	const char* cardTitle = "Game found";
	const char* cardValue = "hl.exe running";
	const char* cardSub = "Ready when you are.";
	ImVec4 cardValueColor = Theme::Success;

	if (strcmp(statusText, "sakura.dll is missing!") == 0)
	{
		cardTitle = "Loader error";
		cardValue = "sakura.dll missing";
		cardValueColor = Theme::Error;
		cardSub = "Put sakura.dll next to the injector.";
	}
	else if (strcmp(statusText, "Injected!") == 0)
	{
		cardTitle = "Injected";
		cardValue = "sakura.dll loaded";
		cardValueColor = Theme::Accent;
		cardSub = "Have fun.";
	}
	else if (!gameRunning)
	{
		cardTitle = "Game not found";
		cardValue = "hl.exe missing";
		cardValueColor = Theme::Warning;
		cardSub = "Start Counter-Strike 1.6 first.";
	}

	// slide card content in whenever the status changes (menu page-slide feel)
	static char shownCardValue[64] = {};
	static float cardEase = 1.0f;

	if (strcmp(shownCardValue, cardValue) != 0)
	{
		snprintf(shownCardValue, sizeof(shownCardValue), "%s", cardValue);
		cardEase = 0.0f;
	}
	else
	{
		cardEase = AnimApproach(cardEase, 1.0f, 14.0f);
	}

	const float cardSlide = (1.0f - EaseOutCubic(cardEase)) * 10.0f;

	static ImVec4 shownValueColor = Theme::Success;

	float colorDt = ImGui::GetIO().DeltaTime;

	if (colorDt > 0.05f)
		colorDt = 0.05f;

	shownValueColor = Lerp(shownValueColor, cardValueColor, 1.0f - expf(-12.0f * colorDt));

	const float cardTextY = cardMin.y + 20.0f;

	Text(drawList, uiFont, ImVec2(cardMin.x + 20.0f + cardSlide, cardTextY), Alpha(Theme::Text, alpha), cardTitle);

	const ImVec2 cardValueSize = TextSize(uiFont, cardValue);

	Text(drawList, uiFont, ImVec2(cardMax.x - 20.0f - cardValueSize.x + cardSlide, cardTextY), Alpha(shownValueColor, alpha), cardValue);

	Text(drawList, uiFont, ImVec2(cardMin.x + 20.0f + cardSlide, cardTextY + 32.0f), Alpha(Theme::TextDim, alpha), cardSub);

	// toggles
	ImGui::SetCursorScreenPos(ImVec2(position.x + 30.0f, position.y + 322.0f + slideY));
	Toggle("Inject when the game starts", &autoInject, size.x - 60.0f, alpha);

	ImGui::SetCursorScreenPos(ImVec2(position.x + 30.0f, position.y + 362.0f + slideY));
	Toggle("Close after injecting", &autoClose, size.x - 60.0f, alpha);

	// inject button
	const ImVec2 buttonMin(position.x + 30.0f, position.y + size.y - 72.0f + slideY);
	const ImVec2 buttonMax(position.x + size.x - 30.0f, buttonMin.y + 46.0f);

	ImGui::SetCursorScreenPos(buttonMin);
	ImGui::InvisibleButton("##inject", ImVec2(buttonMax.x - buttonMin.x, buttonMax.y - buttonMin.y));

	const bool hovered = ImGui::IsItemHovered();
	const bool pressed = ImGui::IsItemClicked();

	static float hoverAmount = 0.0f;
	static float pressAmount = 0.0f;

	hoverAmount = AnimApproach(hoverAmount, hovered ? 1.0f : 0.0f, 16.0f);
	pressAmount = AnimApproach(pressAmount, ImGui::IsItemActive() ? 1.0f : 0.0f, 26.0f);

	if (hoverAmount > 0.001f)
		drawList->AddRectFilled(ImVec2(buttonMin.x - 3.0f, buttonMin.y - 3.0f), ImVec2(buttonMax.x + 3.0f, buttonMax.y + 3.0f),
			ImGui::GetColorU32(Alpha(Theme::Accent, 0.12f * hoverAmount * alpha)), 13.0f);

	ImVec4 buttonColor = Lerp(Theme::Accent, ImVec4(1.0f, 0.68f, 0.82f, 1.0f), hoverAmount);
	buttonColor = Lerp(buttonColor, Theme::AccentDark, 0.25f * pressAmount);

	drawList->AddRectFilled(buttonMin, buttonMax, ImGui::GetColorU32(Alpha(buttonColor, alpha)), 10.0f);

	const char* buttonText = "Inject";
	const ImVec2 buttonTextSize = TextSize(uiFont, buttonText);

	Text(drawList, uiFont,
		ImVec2(buttonMin.x + (buttonMax.x - buttonMin.x - buttonTextSize.x) * 0.5f,
			buttonMin.y + (buttonMax.y - buttonMin.y - buttonTextSize.y) * 0.5f + pressAmount * 1.0f),
		Alpha(ImVec4(0.10f, 0.07f, 0.10f, 1.0f), alpha), buttonText);

	if (pressed)
		Sakura::Inject();

	// auto inject once per activation
	if (autoInject && !autoInjectDone)
	{
		autoInjectDone = true;
		Sakura::Inject();
	}
	else if (!autoInject)
	{
		autoInjectDone = false;
	}

	ImGui::End();
}

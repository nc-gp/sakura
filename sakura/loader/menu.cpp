#include "../../imgui/imgui.h"
#include "../source/fonts/font.h"

#include "menu.h"
#include "injector.h"

#include <windows.h>
#include <cfloat>
#include <cmath>
#include <cstdio>

namespace
{
	const ImVec4 kBackgroundTop = ImVec4(0.09f, 0.05f, 0.08f, 1.0f);
	const ImVec4 kBackgroundBottom = ImVec4(0.05f, 0.02f, 0.04f, 1.0f);
	const ImVec4 kAccent = ImVec4(0.97f, 0.19f, 0.98f, 1.0f);
	const ImVec4 kAccentDark = ImVec4(0.45f, 0.10f, 0.39f, 1.0f);
	const ImVec4 kText = ImVec4(0.94f, 0.92f, 0.94f, 1.0f);
	const ImVec4 kTextDim = ImVec4(0.55f, 0.47f, 0.53f, 1.0f);
	const ImVec4 kPanel = ImVec4(1.0f, 1.0f, 1.0f, 0.04f);
	const ImVec4 kSuccess = ImVec4(0.44f, 0.86f, 0.53f, 1.0f);
	const ImVec4 kWarning = ImVec4(0.98f, 0.66f, 0.28f, 1.0f);
	const ImVec4 kError = ImVec4(0.96f, 0.33f, 0.38f, 1.0f);

	ImFont* titleFont = nullptr;
	ImFont* uiFont = nullptr;

	bool autoClose = false;
	bool autoInject = false;
	bool autoInjectDone = false;

	char modulePath[MAX_PATH];
	char moduleName[32];
	char statusText[64];
	ImVec4 statusColor = kTextDim;

	PROCESS_INFORMATION processInfo;

	ImVec4 Lerp(const ImVec4& from, const ImVec4& to, const float amount)
	{
		return ImVec4(
			from.x + (to.x - from.x) * amount,
			from.y + (to.y - from.y) * amount,
			from.z + (to.z - from.z) * amount,
			from.w + (to.w - from.w) * amount);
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

	bool Toggle(const char* label, bool* value, const float width)
	{
		ImGui::PushID(label);

		const ImVec2 position = ImGui::GetCursorScreenPos();

		ImGui::InvisibleButton("##row", ImVec2(width, 26.0f));

		const bool pressed = ImGui::IsItemClicked();
		const bool hovered = ImGui::IsItemHovered();

		if (pressed)
			*value = !*value;

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		Text(drawList, uiFont, ImVec2(position.x, position.y + 5.0f), hovered ? kText : kTextDim, label);

		const ImVec2 trackPos(position.x + width - 40.0f, position.y + 4.0f);
		const ImVec2 trackEnd(trackPos.x + 40.0f, trackPos.y + 18.0f);

		drawList->AddRectFilled(trackPos, trackEnd,
			ImGui::GetColorU32(*value ? kAccent : ImVec4(0.22f, 0.16f, 0.20f, 1.0f)), 9.0f);

		const float knobX = *value ? trackEnd.x - 9.0f : trackPos.x + 9.0f;

		drawList->AddCircleFilled(ImVec2(knobX, trackPos.y + 9.0f), 6.5f, IM_COL32(255, 255, 255, 255));

		ImGui::PopID();

		return pressed;
	}
}

void Sakura::Init()
{
	snprintf(moduleName, sizeof(moduleName), "sakura.dll");
	SetStatus("Ready", kTextDim);
}

void Sakura::InitStyles()
{
	ImGuiStyle& style = ImGui::GetStyle();

	style.WindowPadding = ImVec2(0, 0);
	style.WindowBorderSize = 0;
	style.FrameBorderSize = 0;
	style.ScrollbarSize = 0;

	ImGuiIO& io = ImGui::GetIO();

	titleFont = io.Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 28.0f);
	uiFont = io.Fonts->AddFontFromMemoryCompressedTTF(Droid_compressed_data, Droid_compressed_size, 14.0f);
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
		SetStatus("sakura.dll is missing!", kError);
		moduleExists = false;
	}

	if (Injector::GetProcessInfo("hl.exe", &processInfo) == false && moduleExists)
	{
		SetStatus("hl.exe is missing!", kWarning);
		processExists = false;
	}

	if (moduleExists && processExists && Injector::InjectModule("hl.exe", modulePath) == true)
	{
		SetStatus("Injected!", kSuccess);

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

	drawList->AddRectFilledMultiColor(position, ImVec2(position.x + size.x, position.y + size.y),
		ImGui::GetColorU32(kBackgroundTop), ImGui::GetColorU32(kBackgroundTop),
		ImGui::GetColorU32(kBackgroundBottom), ImGui::GetColorU32(kBackgroundBottom));

	drawList->AddRectFilled(position, ImVec2(position.x + size.x, position.y + 2.0f), ImGui::GetColorU32(kAccent));

	// header
	Text(drawList, titleFont, ImVec2(position.x + 20.0f, position.y + 10.0f), kAccent, "SAKURA");
	Text(drawList, uiFont, ImVec2(position.x + 21.0f, position.y + 44.0f), kTextDim, "injector");

	// close button
	ImGui::SetCursorScreenPos(ImVec2(position.x + size.x - 38.0f, position.y + 14.0f));

	if (ImGui::InvisibleButton("##close", ImVec2(24.0f, 24.0f)))
		PostQuitMessage(0);

	const bool closeHovered = ImGui::IsItemHovered();

	Text(drawList, uiFont, ImVec2(position.x + size.x - 31.0f, position.y + 16.0f),
		closeHovered ? kAccent : kTextDim, "x");

	// status pill
	const ImVec2 statusMin(position.x + 20.0f, position.y + 78.0f);
	const ImVec2 statusMax(position.x + size.x - 20.0f, statusMin.y + 36.0f);

	drawList->AddRectFilled(statusMin, statusMax, ImGui::GetColorU32(kPanel), 8.0f);

	const float pulse = 0.6f + 0.4f * (0.5f + 0.5f * sinf((float)ImGui::GetTime() * 4.0f));

	drawList->AddCircleFilled(ImVec2(statusMin.x + 16.0f, statusMin.y + 18.0f), 4.0f,
		ImGui::GetColorU32(ImVec4(statusColor.x, statusColor.y, statusColor.z, statusColor.w * pulse)));

	Text(drawList, uiFont, ImVec2(statusMin.x + 28.0f, statusMin.y + 11.0f), statusColor, statusText);

	// toggles
	ImGui::SetCursorScreenPos(ImVec2(position.x + 20.0f, position.y + 126.0f));
	Toggle("Auto inject", &autoInject, size.x - 40.0f);

	ImGui::SetCursorScreenPos(ImVec2(position.x + 20.0f, position.y + 156.0f));
	Toggle("Auto close on inject", &autoClose, size.x - 40.0f);

	// inject button
	const bool enabled = !autoInject;

	const ImVec2 buttonMin(position.x + 20.0f, position.y + size.y - 58.0f);
	const ImVec2 buttonMax(position.x + size.x - 20.0f, position.y + size.y - 18.0f);

	ImGui::SetCursorScreenPos(buttonMin);
	ImGui::InvisibleButton("##inject", ImVec2(buttonMax.x - buttonMin.x, buttonMax.y - buttonMin.y));

	const bool buttonHovered = ImGui::IsItemHovered() && enabled;
	const bool buttonPressed = ImGui::IsItemClicked() && enabled;

	static float hoverAmount = 0.0f;

	float speed = ImGui::GetIO().DeltaTime * 12.0f;

	if (speed > 1.0f)
		speed = 1.0f;

	hoverAmount += ((buttonHovered ? 1.0f : 0.0f) - hoverAmount) * speed;

	const ImVec4 buttonColor = Lerp(kAccentDark, kAccent, enabled ? hoverAmount : 0.0f);

	drawList->AddRectFilled(buttonMin, buttonMax, ImGui::GetColorU32(buttonColor), 8.0f);

	const char* buttonText = enabled ? "INJECT" : "AUTO INJECT";

	const ImVec2 textSize = uiFont
		? uiFont->CalcTextSizeA(uiFont->FontSize, FLT_MAX, 0.0f, buttonText)
		: ImGui::CalcTextSize(buttonText);

	Text(drawList, uiFont,
		ImVec2(buttonMin.x + (buttonMax.x - buttonMin.x - textSize.x) * 0.5f,
			buttonMin.y + (buttonMax.y - buttonMin.y - textSize.y) * 0.5f),
		enabled ? ImVec4(1, 1, 1, 1) : kTextDim, buttonText);

	if (buttonPressed)
		Sakura::Inject();

	// run auto inject once per activation instead of every frame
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

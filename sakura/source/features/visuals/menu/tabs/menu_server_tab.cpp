#include "../../../../client.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	ImFont* SmallFont()
	{
		return Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : ImGui::GetFont();
	}

	ImFont* HeadingFont()
	{
		return Sakura::Menu::Fonts::titleTabFont ? Sakura::Menu::Fonts::titleTabFont : SmallFont();
	}

	ImU32 TextColor(const float alpha)
	{
		return Sakura::Menu::Ui::TextColor(alpha);
	}

	ImU32 MutedColor(const float alpha)
	{
		return Sakura::Menu::Ui::MutedColor(alpha);
	}

	ImU32 BorderColor(const float alpha)
	{
		return Sakura::Menu::Ui::BorderColor(alpha);
	}

	ImU32 AccentColor(const float alpha)
	{
		return Sakura::Menu::Ui::AccentColor(alpha);
	}

	ImU32 RowLineColor(const float alpha)
	{
		return ImGui::GetColorU32(ImVec4(0.20f, 0.16f, 0.23f, alpha));
	}

	ImU32 WidgetBgColor(const float alpha, const float brightness = 0.0f)
	{
		ImVec4 c(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha);
		if (brightness > 0.0f)
			c = ImLerp(c, ImVec4(1.0f, 1.0f, 1.0f, alpha), brightness);
		c.w = alpha;
		return ImGui::GetColorU32(c);
	}

	float DrawCompactCheckbox(const char* label, float* value, const float x, const float y)
	{
		ImFont* font = SmallFont();
		const float fs = font->FontSize;
		const ImVec2 textSize = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
		const float box = 12.0f;
		const float gap = 7.0f;
		const float totalWidth = box + gap + textSize.x;
		const float height = 22.0f;

		ImGui::PushID(label);
		ImGui::SetCursorScreenPos(ImVec2(x, y));
		const bool clicked = ImGui::InvisibleButton("##checkbox", ImVec2(totalWidth, height));
		const bool hovered = ImGui::IsItemHovered();
		ImGui::PopID();

		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		const ImVec2 boxMin(x, y + (height - box) * 0.5f);
		const ImVec2 boxMax(boxMin.x + box, boxMin.y + box);
		const bool on = value && *value != 0.0f;

		if (on)
		{
			dl->AddRectFilled(boxMin, boxMax, AccentColor(alpha), 3.0f);
			const ImU32 checkColor = ImGui::GetColorU32(ImVec4(0.09f, 0.07f, 0.10f, alpha));
			dl->AddLine(ImVec2(boxMin.x + 2.5f, boxMin.y + 6.0f), ImVec2(boxMin.x + 5.2f, boxMin.y + 9.0f), checkColor, 1.8f);
			dl->AddLine(ImVec2(boxMin.x + 5.2f, boxMin.y + 9.0f), ImVec2(boxMin.x + 9.6f, boxMin.y + 3.4f), checkColor, 1.8f);
		}
		else
		{
			dl->AddRectFilled(boxMin, boxMax, WidgetBgColor(alpha, 0.02f), 3.0f);
			dl->AddRect(boxMin, boxMax, hovered ? AccentColor(alpha) : BorderColor(alpha), 3.0f, 0, 1.0f);
		}

		dl->AddText(font, fs, ImVec2(x + box + gap, y + (height - textSize.y) * 0.5f),
			hovered ? TextColor(alpha) : MutedColor(alpha), label);

		if (clicked && value)
			*value = on ? 0.0f : 1.0f;

		return totalWidth;
	}

	bool DrawCompactButton(const char* id, const char* label, const ImVec2 pos, const ImVec2 size)
	{
		ImGui::PushID(id);
		ImGui::SetCursorScreenPos(pos);
		const bool clicked = ImGui::InvisibleButton("##button", size);
		const bool hovered = ImGui::IsItemHovered();
		ImGui::PopID();

		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		const ImVec2 buttonMax(pos.x + size.x, pos.y + size.y);
		dl->AddRectFilled(pos, buttonMax, WidgetBgColor(alpha, hovered ? 0.06f : 0.0f), 6.0f);
		dl->AddRect(pos, buttonMax, hovered ? AccentColor(alpha) : BorderColor(alpha), 6.0f, 0, 1.0f);

		ImFont* font = SmallFont();
		const float fs = font->FontSize;
		const ImVec2 textSize = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
		dl->AddText(font, fs, ImVec2(pos.x + (size.x - textSize.x) * 0.5f, pos.y + (size.y - textSize.y) * 0.5f),
			TextColor(alpha), label);

		return clicked;
	}

	bool DrawSmallInput(const char* id, char* buffer, const size_t size, const char* hint, const ImVec2 pos, const float width, const bool enterReturnsTrue = false)
	{
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImFont* font = SmallFont();

		ImGui::PushID(id);
		ImGui::PushFont(font);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5.0f, 4.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], 0.75f * alpha));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(cvar.visual_menu_color_widgets[0] + 0.04f, cvar.visual_menu_color_widgets[1] + 0.04f, cvar.visual_menu_color_widgets[2] + 0.04f, 0.85f * alpha));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(cvar.visual_menu_color_widgets[0] + 0.06f, cvar.visual_menu_color_widgets[1] + 0.06f, cvar.visual_menu_color_widgets[2] + 0.06f, 0.95f * alpha));
		ImGui::PushStyleColor(ImGuiCol_Border, BorderColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_Text, TextColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, MutedColor(alpha));
		ImGui::SetCursorScreenPos(pos);
		ImGui::SetNextItemWidth(width);
		const ImGuiInputTextFlags flags = enterReturnsTrue ? ImGuiInputTextFlags_EnterReturnsTrue : 0;
		const bool result = ImGui::InputTextWithHint("##input", hint ? hint : "", buffer, size, flags);
		ImGui::PopStyleColor(6);
		ImGui::PopStyleVar(3);
		ImGui::PopFont();
		ImGui::PopID();
		return result;
	}

	struct CvarGroup
	{
		const char* title;
		const char* entries[6];
		int count;
	};

	const CvarGroup kCvarGroups[] = {
		{ "Movement", { "cl_movespeedkey", "cl_forwardspeed", "cl_sidespeed", "cl_upspeed", "cl_yawspeed", "cl_pitchspeed" }, 6 },
		{ "Network", { "cl_lc", "cl_lw", "cl_cmdrate", nullptr, nullptr, nullptr }, 3 },
		{ "Video and other", { "fps_max", "fps_override", "gl_vsync", "developer", "cl_minmodels", nullptr }, 5 },
	};

	Sakura::NetExploits::LiarEntry* FindLiarEntry(const char* name)
	{
		if (!name)
			return nullptr;

		for (int i = 0; i < Sakura::NetExploits::g_liarEntryCount; ++i)
		{
			Sakura::NetExploits::LiarEntry& entry = Sakura::NetExploits::g_liarEntries[i];
			if (entry.name && _stricmp(entry.name, name) == 0)
				return &entry;
		}

		return nullptr;
	}

	std::string TrimString(const std::string& value)
	{
		size_t begin = 0;
		while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])))
			++begin;

		size_t end = value.size();
		while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])))
			--end;

		return value.substr(begin, end - begin);
	}

	void ParseBlockedCommands(std::vector<std::string>& commands)
	{
		commands.clear();

		const char* text = Sakura::NetExploits::g_cmdFilterCommands;
		if (!text)
			return;

		std::string current;
		for (const char* p = text; ; ++p)
		{
			const char c = *p;
			if (c == '\0' || c == ';' || c == ',' || std::isspace(static_cast<unsigned char>(c)))
			{
				const std::string token = TrimString(current);
				if (!token.empty())
					commands.push_back(token);
				current.clear();
				if (c == '\0')
					break;
			}
			else
			{
				current += c;
			}
		}
	}

	void RebuildBlockedCommands(const std::vector<std::string>& commands)
	{
		std::string output;
		for (size_t i = 0; i < commands.size(); ++i)
		{
			if (i > 0)
				output += "; ";
			output += commands[i];
		}

		strncpy_s(Sakura::NetExploits::g_cmdFilterCommands, sizeof(Sakura::NetExploits::g_cmdFilterCommands), output.c_str(), _TRUNCATE);
		Sakura::NetExploits::g_cmdFilterCommands[sizeof(Sakura::NetExploits::g_cmdFilterCommands) - 1] = '\0';
	}

	bool ContainsBlockedCommand(const std::vector<std::string>& commands, const std::string& name)
	{
		for (const std::string& command : commands)
		{
			if (_stricmp(command.c_str(), name.c_str()) == 0)
				return true;
		}
		return false;
	}

	void DrawReportedValuesPanel(const ImVec2& pos, const float width)
	{
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();

		float checkboxX = pos.x;
		const float checkboxY = pos.y + 4.0f;
		checkboxX += DrawCompactCheckbox("Server liar", &cvar.misc_net_liar_enable, checkboxX, checkboxY) + 18.0f;
		checkboxX += DrawCompactCheckbox("Monitor network messages", &cvar.misc_net_monitor, checkboxX, checkboxY) + 18.0f;
		dl->AddLine(ImVec2(pos.x, pos.y + 31.0f), ImVec2(pos.x + width, pos.y + 31.0f), BorderColor(alpha), 1.0f);

		const float columnGap = 18.0f;
		const float columnWidth = (width - columnGap * 2.0f) / 3.0f;
		const float columnsTop = pos.y + 43.0f;
		const float rowHeight = 32.0f;
		const float headingHeight = 24.0f;
		const float inputWidth = 66.0f;
		ImFont* headingFont = HeadingFont();
		ImFont* smallFont = SmallFont();
		const float headingSize = headingFont->FontSize;
		const float smallSize = smallFont->FontSize;
		const int groupCount = static_cast<int>(sizeof(kCvarGroups) / sizeof(kCvarGroups[0]));

		float maxRowsBottom = columnsTop + headingHeight;

		for (int groupIndex = 0; groupIndex < groupCount; ++groupIndex)
		{
			const CvarGroup& group = kCvarGroups[groupIndex];
			const float columnX = pos.x + groupIndex * (columnWidth + columnGap);

			dl->AddText(headingFont, headingSize, ImVec2(columnX, columnsTop), AccentColor(alpha), group.title);
			float rowY = columnsTop + headingHeight;

			for (int entryIndex = 0; entryIndex < group.count; ++entryIndex)
			{
				const char* name = group.entries[entryIndex];
				Sakura::NetExploits::LiarEntry* entry = FindLiarEntry(name);
				if (!entry)
					continue;

				const bool changed = entry->defaultValue && std::strcmp(entry->value, entry->defaultValue) != 0;
				if (changed)
					dl->AddCircleFilled(ImVec2(columnX + 3.0f, rowY + rowHeight * 0.5f), 3.0f, AccentColor(alpha));

				dl->AddText(smallFont, smallSize, ImVec2(columnX + 11.0f, rowY + (rowHeight - smallSize) * 0.5f), TextColor(alpha), entry->name);

				const float inputX = columnX + columnWidth - inputWidth;
				DrawSmallInput(entry->name, entry->value, sizeof(entry->value), "", ImVec2(inputX, rowY + 4.0f), inputWidth);
				dl->AddLine(ImVec2(columnX, rowY + rowHeight - 0.5f), ImVec2(columnX + columnWidth, rowY + rowHeight - 0.5f), RowLineColor(alpha), 1.0f);

				rowY += rowHeight;
			}

			if (rowY > maxRowsBottom)
				maxRowsBottom = rowY;
		}

		const float buttonY = maxRowsBottom + 14.0f;
		if (DrawCompactButton("reset_reported_values", "Reset all", ImVec2(pos.x, buttonY), ImVec2(92.0f, 28.0f)))
		{
			for (int i = 0; i < Sakura::NetExploits::g_liarEntryCount; ++i)
			{
				Sakura::NetExploits::LiarEntry& entry = Sakura::NetExploits::g_liarEntries[i];
				strncpy_s(entry.value, sizeof(entry.value), entry.defaultValue ? entry.defaultValue : "", _TRUNCATE);
				entry.value[sizeof(entry.value) - 1] = '\0';
			}
		}
	}

	void DrawCommandFilterPanel(const ImVec2& pos, const float width)
	{
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();

		float checkboxX = pos.x;
		const float checkboxY = pos.y + 4.0f;
		checkboxX += DrawCompactCheckbox("Command filter", &cvar.misc_net_cmd_filter_enable, checkboxX, checkboxY) + 18.0f;
		checkboxX += DrawCompactCheckbox("Filter all commands", &cvar.misc_net_cmd_filter_all, checkboxX, checkboxY) + 18.0f;
		checkboxX += DrawCompactCheckbox("Print blocked", &cvar.misc_net_cmd_filter_print_blocked, checkboxX, checkboxY) + 18.0f;
		checkboxX += DrawCompactCheckbox("Print every", &cvar.misc_net_cmd_filter_print_every, checkboxX, checkboxY) + 18.0f;
		dl->AddLine(ImVec2(pos.x, pos.y + 31.0f), ImVec2(pos.x + width, pos.y + 31.0f), BorderColor(alpha), 1.0f);

		ImFont* headingFont = HeadingFont();
		ImFont* smallFont = SmallFont();
		const float headingSize = headingFont->FontSize;
		const float smallSize = smallFont->FontSize;
		dl->AddText(headingFont, headingSize, ImVec2(pos.x, pos.y + 43.0f), AccentColor(alpha), "Blocked commands");

		std::vector<std::string> commands;
		ParseBlockedCommands(commands);

		const float tagsTop = pos.y + 68.0f;
		const float tagHeight = 26.0f;
		const float tagGap = 6.0f;
		const float tagPadding = 9.0f;
		float tagX = pos.x;
		float tagY = tagsTop;
		int removeIndex = -1;

		dl->PushClipRect(ImVec2(pos.x, tagsTop - 2.0f), ImVec2(pos.x + width, pos.y + 245.0f), true);
		for (int i = 0; i < static_cast<int>(commands.size()); ++i)
		{
			const std::string text = commands[i] + "  x";
			const ImVec2 textSize = smallFont->CalcTextSizeA(smallSize, FLT_MAX, 0.0f, text.c_str());
			const float tagWidth = textSize.x + tagPadding * 2.0f;

			if (tagX > pos.x && tagX + tagWidth > pos.x + width)
			{
				tagX = pos.x;
				tagY += tagHeight + tagGap;
			}

			ImGui::PushID(i);
			ImGui::SetCursorScreenPos(ImVec2(tagX, tagY));
			const bool clicked = ImGui::InvisibleButton("##tag", ImVec2(tagWidth, tagHeight));
			const bool hovered = ImGui::IsItemHovered();
			ImGui::PopID();

			const ImVec2 tagMax(tagX + tagWidth, tagY + tagHeight);
			dl->AddRectFilled(ImVec2(tagX, tagY), tagMax, WidgetBgColor(alpha, hovered ? 0.06f : 0.0f), 6.0f);
			dl->AddRect(ImVec2(tagX, tagY), tagMax, hovered ? AccentColor(alpha) : BorderColor(alpha), 6.0f, 0, 1.0f);
			dl->AddText(smallFont, smallSize, ImVec2(tagX + tagPadding, tagY + (tagHeight - textSize.y) * 0.5f),
				hovered ? TextColor(alpha) : MutedColor(alpha), text.c_str());

			if (clicked)
				removeIndex = i;

			tagX += tagWidth + tagGap;
		}
		dl->PopClipRect();

		if (removeIndex >= 0 && removeIndex < static_cast<int>(commands.size()))
		{
			commands.erase(commands.begin() + removeIndex);
			RebuildBlockedCommands(commands);
		}

		const float inputY = tagY + tagHeight + 14.0f;
		static char addCommandBuffer[64] = {};
		const float inputWidth = 260.0f;
		if (DrawSmallInput("add_blocked_command", addCommandBuffer, sizeof(addCommandBuffer), "Add a command, press Enter",
			ImVec2(pos.x, inputY), inputWidth, true))
		{
			const std::string value = TrimString(addCommandBuffer);
			if (!value.empty())
			{
				ParseBlockedCommands(commands);
				if (!ContainsBlockedCommand(commands, value))
				{
					commands.push_back(value);
					RebuildBlockedCommands(commands);
				}
			}
			addCommandBuffer[0] = '\0';
		}
	}
}

void Sakura::Menu::Tabs::Server::ReportedValues()
{
	Sakura::Menu::Ui::Custom(DrawReportedValuesPanel, 315.0f);
}

void Sakura::Menu::Tabs::Server::CommandFilter()
{
	Sakura::Menu::Ui::Custom(DrawCommandFilterPanel, 265.0f);
}

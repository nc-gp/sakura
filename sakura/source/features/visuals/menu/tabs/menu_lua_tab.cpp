#include "../../../../client.h"

namespace
{
	constexpr float kLuaPanelHeight = 366.0f;
	int g_selectedScript = 0;

	std::string ScriptDisplayName(const std::string& file)
	{
		if (file.size() > 4)
		{
			std::string suffix = file.substr(file.size() - 4);
			for (char& c : suffix)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			if (suffix == ".lua")
				return file.substr(0, file.size() - 4);
		}
		return file;
	}

	void DrawLuaClippedText(ImDrawList* dl, ImFont* font, float font_size, const ImVec2& pos, float max_width, ImU32 color, const char* text)
	{
		if (!text || !text[0] || max_width <= 1.0f)
			return;
		dl->PushClipRect(pos, ImVec2(pos.x + max_width, pos.y + font_size + 4.0f), true);
		dl->AddText(font, font_size, pos, color, text);
		dl->PopClipRect();
	}

	void DrawLuaScriptPanel(const ImVec2& pos, const float width)
	{
		auto& scripts = Sakura::Lua::scripts;
		if (scripts.empty())
			g_selectedScript = 0;
		else if (g_selectedScript < 0 || g_selectedScript >= (int)scripts.size())
			g_selectedScript = 0;

		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
		ImFont* body_font = Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : ImGui::GetFont();
		const float body_fs = body_font->FontSize;
		const float small_fs = body_fs * 0.78f;
		const ImVec4 text_vec = ImVec4(0.953f, 0.918f, 0.941f, alpha);
		const ImVec4 muted_vec = ImVec4(0.659f, 0.596f, 0.651f, alpha);
		const ImU32 text_col = Sakura::Menu::Ui::TextColor(alpha);
		const ImU32 muted_col = Sakura::Menu::Ui::MutedColor(alpha);
		const ImU32 accent_col = Sakura::Menu::Ui::AccentColor(alpha);
		const ImU32 border_col = Sakura::Menu::Ui::BorderColor(alpha);
		const ImU32 card_bg = ImGui::GetColorU32(ImVec4(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha));
		const ImU32 selected_bg = ImGui::GetColorU32(ImVec4(cvar.visual_menu_color_tab_selected[0], cvar.visual_menu_color_tab_selected[1], cvar.visual_menu_color_tab_selected[2], alpha));
		const float left_w = ImClamp(width * 0.30f, 180.0f, 240.0f);
		const float gap = 14.0f;
		const float right_w = width - left_w - gap;

		ImGui::PushFont(body_font);
		ImGui::PushID("sakura_lua_panel");

		const float list_h = kLuaPanelHeight - 24.0f;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.125f, 0.098f, 0.149f, 0.35f * alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.227f, 0.157f, 0.220f, alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.30f, 0.21f, 0.29f, alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, accent_col);
		ImGui::SetCursorScreenPos(pos);
		if (ImGui::BeginChild("##sakura_lua_list", ImVec2(left_w, list_h), false))
		{
			ImDrawList* cdl = ImGui::GetWindowDrawList();
			const float row_h = 32.0f;
			const float row_w = ImGui::GetContentRegionAvail().x;
			for (int i = 0; i < (int)scripts.size(); ++i)
			{
				ImGui::PushID(i);
				ImGui::SetCursorPos(ImVec2(0.0f, i * row_h));
				const bool clicked = ImGui::InvisibleButton("##sakura_lua_row", ImVec2(row_w, row_h));
				const bool hovered = ImGui::IsItemHovered();
				const ImVec2 row_min = ImGui::GetItemRectMin();
				const ImVec2 row_max = ImGui::GetItemRectMax();
				const bool selected = (i == g_selectedScript);
				if (selected)
				{
					cdl->AddRectFilled(row_min, row_max, selected_bg, 6.0f);
					cdl->AddRectFilled(row_min, ImVec2(row_min.x + 3.0f, row_max.y), accent_col, 1.5f);
				}
				else if (hovered)
				{
					cdl->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.04f * alpha)), 6.0f);
				}

				if (scripts[i].HasCallback(Sakura::Lua::SAKURA_CALLBACK_AT_RENDERING_MENU))
				{
					const char* tag = "UI";
					const ImVec2 tag_sz = body_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, tag);
					const float tag_w = tag_sz.x + 12.0f;
					const ImVec2 tag_min(row_max.x - tag_w - 8.0f, row_min.y + (row_h - 17.0f) * 0.5f);
					const ImVec2 tag_max(tag_min.x + tag_w, tag_min.y + 17.0f);
					cdl->AddRect(tag_min, tag_max, border_col, 8.5f, 0, 1.0f);
					cdl->AddText(body_font, small_fs, ImVec2(tag_min.x + 6.0f, tag_min.y + (17.0f - tag_sz.y) * 0.5f), muted_col, tag);
				}

				const std::string display = ScriptDisplayName(scripts[i].GetName());
				const ImVec2 name_sz = body_font->CalcTextSizeA(body_fs, FLT_MAX, 0.0f, display.c_str());
				DrawLuaClippedText(cdl, body_font, body_fs, ImVec2(row_min.x + 12.0f, row_min.y + (row_h - name_sz.y) * 0.5f), row_w - 55.0f, text_col, display.c_str());
				if (clicked)
					g_selectedScript = i;
				ImGui::PopID();
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		char count_buf[64];
		snprintf(count_buf, sizeof(count_buf), "%d script%s loaded", (int)scripts.size(), scripts.size() == 1 ? "" : "s");
		DrawLuaClippedText(dl, body_font, small_fs, ImVec2(pos.x + 4.0f, pos.y + kLuaPanelHeight - 18.0f), left_w, muted_col, count_buf);

		const float right_x = pos.x + left_w + gap;
		dl->AddRectFilled(ImVec2(right_x, pos.y), ImVec2(right_x + right_w, pos.y + kLuaPanelHeight), card_bg, 12.0f);

		if (scripts.empty())
		{
			DrawLuaClippedText(dl, body_font, body_fs, ImVec2(right_x + 18.0f, pos.y + 18.0f), right_w - 36.0f, text_col, "No Lua scripts loaded");
			DrawLuaClippedText(dl, body_font, small_fs, ImVec2(right_x + 18.0f, pos.y + 46.0f), right_w - 36.0f, muted_col, "Place .lua files in the scripts folder and press Reload Lua.");
			ImGui::PopID();
			ImGui::PopFont();
			return;
		}

		auto& selected_script = scripts[g_selectedScript];
		const std::string selected_name = ScriptDisplayName(selected_script.GetName());
		const bool has_menu_callback = selected_script.HasCallback(Sakura::Lua::SAKURA_CALLBACK_AT_RENDERING_MENU);
		const float pad = 16.0f;
		const float rx = right_x + pad;
		const float rw = right_w - pad * 2.0f;
		const float title_y = pos.y + 14.0f;
		DrawLuaClippedText(dl, body_font, body_fs + 4.0f, ImVec2(rx, title_y), rw, text_col, selected_name.c_str());
		DrawLuaClippedText(dl, body_font, small_fs, ImVec2(rx, title_y + 28.0f), rw, muted_col, has_menu_callback ? "On Menu Render" : "No menu callback");

		if (!has_menu_callback)
		{
			DrawLuaClippedText(dl, body_font, body_fs, ImVec2(rx, pos.y + 74.0f), rw, muted_col, "This script does not register a menu callback.");
			ImGui::PopID();
			ImGui::PopFont();
			return;
		}

		const ImVec2 body_pos(rx, pos.y + 56.0f);
		const ImVec2 body_size(rw, kLuaPanelHeight - 72.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(ImVec4(0.125f, 0.098f, 0.149f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(ImVec4(0.18f, 0.14f, 0.22f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(ImVec4(0.23f, 0.17f, 0.27f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetColorU32(ImVec4(0.125f, 0.098f, 0.149f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetColorU32(ImVec4(0.24f, 0.17f, 0.25f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetColorU32(ImVec4(0.32f, 0.21f, 0.31f, alpha)));
		ImGui::PushStyleColor(ImGuiCol_Header, accent_col);
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Sakura::Menu::Ui::AccentColor(0.75f * alpha));
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, accent_col);
		ImGui::PushStyleColor(ImGuiCol_CheckMark, accent_col);
		ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent_col);
		ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, accent_col);
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(text_vec));
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImGui::GetColorU32(muted_vec));
		ImGui::PushStyleColor(ImGuiCol_Border, border_col);
		ImGui::SetCursorScreenPos(body_pos);
		if (ImGui::BeginChild("##sakura_lua_render", body_size, false))
		{
			ImFont* control_font = Sakura::Menu::Fonts::titleTabFont ? Sakura::Menu::Fonts::titleTabFont : body_font;
			ImGui::PushFont(control_font);
			Sakura::Lua::DispatchScript(selected_script, Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_RENDERING_MENU);
			ImGui::PopFont();
		}
		ImGui::EndChild();
		ImGui::PopStyleColor(16);
		ImGui::PopStyleVar(3);

		ImGui::PopID();
		ImGui::PopFont();
	}
}

void Sakura::Menu::Tabs::LuaTab::Scripts()
{
	Sakura::Menu::Ui::Custom([](const ImVec2& pos, const float width) {
		(void)width;
		ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + 4.0f));
		if (Sakura::Menu::Widgets::LuaButton("Reload Lua", true))
		{
			Sakura::Lua::Reload();
			Sakura::Sound::ReInit();
			Toast::Create(3, "Reloaded LUA");
		}
	}, 38.0f);
	Sakura::Menu::Ui::Custom(DrawLuaScriptPanel, kLuaPanelHeight);
}

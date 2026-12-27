#include "../../../../client.h"

namespace
{
	struct MenuThemePreset
	{
		const char* name;
		float accent[3];
		float header[3];
		float items[3];
		float footer[3];
		float widgets[3];
		float tab_selected[3];
		float subtab_selected[3];
		float logo[3];
		float footer_text[3];
		float combo_bg[3];
		float slider_bg[3];
	};

	void SetMenuPresetColor(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
		dst[3] = 1.0f;
	}

	void ApplyMenuPreset(const MenuThemePreset& p)
	{
		SetMenuPresetColor(cvar.visual_menu_color, p.accent);
		SetMenuPresetColor(cvar.visual_menu_color_header, p.header);
		SetMenuPresetColor(cvar.visual_menu_color_items, p.items);
		SetMenuPresetColor(cvar.visual_menu_color_footer, p.footer);
		SetMenuPresetColor(cvar.visual_menu_color_widgets, p.widgets);
		SetMenuPresetColor(cvar.visual_menu_color_tab_selected, p.tab_selected);
		SetMenuPresetColor(cvar.visual_menu_color_subtab_selected, p.subtab_selected);
		SetMenuPresetColor(cvar.visual_menu_color_logo, p.logo);
		SetMenuPresetColor(cvar.visual_menu_color_footer_text, p.footer_text);
		SetMenuPresetColor(cvar.visual_menu_combo_bg_color, p.combo_bg);
		SetMenuPresetColor(cvar.visual_menu_slider_bg_color, p.slider_bg);
		cvar.rainbow_menu = 0.0f;
	}

	const MenuThemePreset kMenuPresets[] =
	{
		{
			"Sakura",
			{ 0.97f, 0.50f, 0.70f },
			{ 0.10f, 0.08f, 0.12f },
			{ 0.09f, 0.07f, 0.10f },
			{ 0.10f, 0.08f, 0.12f },
			{ 0.12f, 0.10f, 0.14f },
			{ 0.17f, 0.13f, 0.19f },
			{ 0.24f, 0.16f, 0.24f },
			{ 0.97f, 0.50f, 0.70f },
			{ 0.55f, 0.51f, 0.56f },
			{ 0.125f, 0.098f, 0.149f },
			{ 0.29f, 0.239f, 0.322f },
		},
		{
			"Midnight",
			{ 0.56f, 0.70f, 1.00f },
			{ 0.07f, 0.09f, 0.14f },
			{ 0.055f, 0.07f, 0.115f },
			{ 0.07f, 0.09f, 0.14f },
			{ 0.10f, 0.125f, 0.19f },
			{ 0.12f, 0.15f, 0.24f },
			{ 0.17f, 0.22f, 0.36f },
			{ 0.56f, 0.70f, 1.00f },
			{ 0.52f, 0.58f, 0.70f },
			{ 0.085f, 0.11f, 0.175f },
			{ 0.18f, 0.22f, 0.33f },
		},
		{
			"Mono",
			{ 0.90f, 0.90f, 0.92f },
			{ 0.105f, 0.105f, 0.115f },
			{ 0.08f, 0.08f, 0.09f },
			{ 0.105f, 0.105f, 0.115f },
			{ 0.15f, 0.15f, 0.17f },
			{ 0.19f, 0.19f, 0.21f },
			{ 0.27f, 0.27f, 0.30f },
			{ 0.90f, 0.90f, 0.92f },
			{ 0.58f, 0.58f, 0.61f },
			{ 0.14f, 0.14f, 0.16f },
			{ 0.25f, 0.25f, 0.28f },
		},
	};

	void DrawMenuPresetRow(const ImVec2& pos, const float width)
	{
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImFont* rf = ImGui::GetFont();
		ImFont* sf = Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : rf;
		const float rfs = rf->FontSize;
		const float sfs = sf->FontSize;
		const float row_h = 39.0f;
		const float cy = pos.y + row_h * 0.5f;

		const ImVec2 label_sz = rf->CalcTextSizeA(rfs, FLT_MAX, 0.0f, "Presets");
		dl->AddText(rf, rfs, ImVec2(pos.x, cy - label_sz.y * 0.5f), Sakura::Menu::Ui::TextColor(alpha), "Presets");

		const int preset_count = 3;
		float widths[preset_count];
		float total_w = 0.0f;
		for (int i = 0; i < preset_count; ++i)
		{
			widths[i] = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, kMenuPresets[i].name).x + 27.0f;
			total_w += widths[i];
		}
		const char* reset_label = "Reset";
		const float reset_w = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, reset_label).x + 12.0f;
		total_w += reset_w + 3.0f * 6.0f;

		float bx = pos.x + width - total_w;
		const float bh = 24.0f;
		const float by = cy - bh * 0.5f;

		for (int i = 0; i < preset_count; ++i)
		{
			ImGui::PushID(700 + i);
			ImGui::SetCursorScreenPos(ImVec2(bx, by));
			const bool clicked = ImGui::InvisibleButton("##theme_preset", ImVec2(widths[i], bh));
			const bool hovered = ImGui::IsItemHovered();
			const float* a = kMenuPresets[i].accent;
			const ImU32 bg = hovered
				? ImGui::GetColorU32(ImVec4(a[0], a[1], a[2], 0.30f * alpha))
				: ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.05f * alpha));
			dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + widths[i], by + bh), bg, bh * 0.5f);
			dl->AddCircleFilled(ImVec2(bx + 11.0f, by + bh * 0.5f), 4.0f, ImGui::GetColorU32(ImVec4(a[0], a[1], a[2], alpha)), 16);
			const ImVec2 lsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, kMenuPresets[i].name);
			dl->AddText(sf, sfs, ImVec2(bx + 19.0f, by + (bh - lsz.y) * 0.5f), Sakura::Menu::Ui::TextColor(alpha), kMenuPresets[i].name);
			ImGui::PopID();
			if (clicked)
				ApplyMenuPreset(kMenuPresets[i]);
			bx += widths[i] + 6.0f;
		}

		ImGui::PushID(799);
		ImGui::SetCursorScreenPos(ImVec2(bx, by));
		const bool reset_clicked = ImGui::InvisibleButton("##theme_reset", ImVec2(reset_w, bh));
		const bool reset_hovered = ImGui::IsItemHovered();
		const ImVec2 rsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, reset_label);
		dl->AddText(sf, sfs, ImVec2(bx + (reset_w - rsz.x) * 0.5f, by + (bh - rsz.y) * 0.5f),
			reset_hovered ? Sakura::Menu::Ui::TextColor(alpha) : Sakura::Menu::Ui::MutedColor(alpha), reset_label);
		ImGui::PopID();
		if (reset_clicked)
			ApplyMenuPreset(kMenuPresets[0]);

		dl->AddLine(ImVec2(pos.x, pos.y + row_h + 0.5f), ImVec2(pos.x + width, pos.y + row_h + 0.5f), Sakura::Menu::Ui::RowLineColor(alpha), 1.0f);
	}

	int g_configSelected = 0;
	bool g_configDeleteArmed = false;
	char g_configNewName[128] = {};
	std::string g_configStatus = "Double-click a config to load it";

	std::string TrimConfigName(const char* text)
	{
		if (!text)
			return std::string();
		std::string value(text);
		size_t first = 0;
		while (first < value.size() && std::isspace(static_cast<unsigned char>(value[first])))
			first++;
		size_t last = value.size();
		while (last > first && std::isspace(static_cast<unsigned char>(value[last - 1])))
			last--;
		return value.substr(first, last - first);
	}

	bool EndsWithIni(const std::string& name)
	{
		if (name.size() < 4)
			return false;
		std::string suffix = name.substr(name.size() - 4);
		for (char& c : suffix)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return suffix == ".ini";
	}

	std::string ConfigDisplayName(const std::string& file)
	{
		return EndsWithIni(file) ? file.substr(0, file.size() - 4) : file;
	}

	std::string ConfigFileNameFromInput(const std::string& input)
	{
		std::string base = EndsWithIni(input) ? input.substr(0, input.size() - 4) : input;
		return base + ".ini";
	}

	bool ConfigNameHasInvalidChars(const std::string& name)
	{
		if (name.empty() || name == "." || name == ".." || name.find("..") != std::string::npos)
			return true;
		return strpbrk(name.c_str(), "\\/:*?\"<>|") != nullptr;
	}

	void ClampConfigIndices()
	{
		if (Sakura::Config::List.empty())
			return;
		if (Sakura::Config::SelectedConfig < 0 || Sakura::Config::SelectedConfig >= (int)Sakura::Config::List.size())
			Sakura::Config::SelectedConfig = 0;
		if (Sakura::Config::DefaultConfig < 0 || Sakura::Config::DefaultConfig >= (int)Sakura::Config::List.size())
			Sakura::Config::DefaultConfig = 0;
		if (g_configSelected < 0 || g_configSelected >= (int)Sakura::Config::List.size())
			g_configSelected = Sakura::Config::SelectedConfig;
	}

	void LoadConfigAt(const int index)
	{
		if (index < 0 || index >= (int)Sakura::Config::List.size())
			return;
		Sakura::Config::SelectedConfig = index;
		LoadCvar();
		if (cvar.gui_key < 0 || cvar.gui_key > 254)
			cvar.gui_key = K_INS;
		const std::string name = ConfigDisplayName(Sakura::Config::List[index]);
		g_configSelected = index;
		g_configDeleteArmed = false;
		g_configStatus = "Loaded " + name;
		Toast::Create(3, "Loaded config %s", name.c_str());
	}

	void SaveConfigAt(const int index)
	{
		if (index < 0 || index >= (int)Sakura::Config::List.size())
			return;
		Sakura::Config::SelectedConfig = index;
		SaveCvar();
		const std::string name = ConfigDisplayName(Sakura::Config::List[index]);
		g_configSelected = index;
		g_configDeleteArmed = false;
		g_configStatus = "Saved to " + name;
		Toast::Create(3, "Saved config %s", name.c_str());
	}

	void ReloadConfigAt(const int index)
	{
		if (index < 0 || index >= (int)Sakura::Config::List.size())
			return;
		Sakura::Config::SelectedConfig = index;
		LoadCvar();
		if (cvar.gui_key < 0 || cvar.gui_key > 254)
			cvar.gui_key = K_INS;
		const std::string name = ConfigDisplayName(Sakura::Config::List[index]);
		g_configSelected = index;
		g_configDeleteArmed = false;
		g_configStatus = "Reloaded " + name;
		Toast::Create(3, "Reloaded config %s", name.c_str());
	}

	void MakeConfigDefaultAt(const int index)
	{
		if (index < 0 || index >= (int)Sakura::Config::List.size())
			return;
		Sakura::Config::DefaultConfig = index;
		Sakura::Config::SaveDefault();
		const std::string name = ConfigDisplayName(Sakura::Config::List[index]);
		g_configDeleteArmed = false;
		g_configStatus = name + " now loads at start";
		Toast::Create(3, "Config %s is now default!", name.c_str());
	}

	void CreateConfigFromInput()
	{
		const std::string trimmed = TrimConfigName(g_configNewName);
		const std::string base = EndsWithIni(trimmed) ? trimmed.substr(0, trimmed.size() - 4) : trimmed;
		if (ConfigNameHasInvalidChars(base))
		{
			g_configStatus = "Enter a new, unused name";
			return;
		}
		const std::string fileName = base + ".ini";
		for (const std::string& existing : Sakura::Config::List)
		{
			if (ConfigDisplayName(existing) == base)
			{
				g_configStatus = "Enter a new, unused name";
				return;
			}
		}
		Sakura::Config::List.push_back(fileName);
		Sakura::Config::ConfigCount = (int)Sakura::Config::List.size() - 1;
		g_configSelected = (int)Sakura::Config::List.size() - 1;
		g_configDeleteArmed = false;
		g_configNewName[0] = '\0';
		g_configStatus = "Created " + base;
		Toast::Create(3, "Created config %s", base.c_str());
	}

	void DeleteConfigAt(const int index)
	{
		if (index <= 0 || index >= (int)Sakura::Config::List.size())
			return;
		if (index == Sakura::Config::SelectedConfig)
		{
			g_configStatus = "Cannot delete the loaded config";
			return;
		}
		const std::string name = ConfigDisplayName(Sakura::Config::List[index]);
		if (Sakura::Config::Delete(index))
		{
			g_configSelected = Sakura::Config::SelectedConfig;
			g_configDeleteArmed = false;
			g_configStatus = "Deleted " + name;
			Toast::Create(3, "Deleted config %s", name.c_str());
		}
		else
		{
			g_configStatus = "Failed to delete " + name;
		}
	}

	void DrawConfigClippedText(ImDrawList* dl, ImFont* font, float font_size, const ImVec2& pos, float max_width, ImU32 color, const char* text)
	{
		if (!text || !text[0] || max_width <= 1.0f)
			return;
		dl->PushClipRect(pos, ImVec2(pos.x + max_width, pos.y + font_size + 4.0f), true);
		dl->AddText(font, font_size, pos, color, text);
		dl->PopClipRect();
	}

	bool DrawConfigButton(const char* id, const ImVec2& pos, const ImVec2& size, const char* label, const int style, const bool disabled, const float alpha, const char* disabled_tip = nullptr)
	{
		ImGui::PushID(id);
		ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
		ImGui::SetCursorScreenPos(pos);
		const bool pressed = ImGui::InvisibleButton("##config_button", size);
		const bool hovered = ImGui::IsItemHovered();
		const bool clicked = pressed && !disabled;

		const ImU32 accent = Sakura::Menu::Ui::AccentColor(alpha);
		const ImVec4 widget_base(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha);
		ImVec4 bg = widget_base;
		ImVec4 border = ImGui::ColorConvertU32ToFloat4(Sakura::Menu::Ui::BorderColor(alpha));
		ImU32 text_col = Sakura::Menu::Ui::TextColor(alpha);

		if (style == 1)
		{
			bg = ImGui::ColorConvertU32ToFloat4(accent);
			border = bg;
			text_col = ImGui::GetColorU32(ImVec4(0.09f, 0.07f, 0.10f, alpha));
		}
		else if (style == 2)
		{
			text_col = disabled ? Sakura::Menu::Ui::MutedColor(alpha * 0.5f) : ImGui::GetColorU32(ImVec4(1.0f, 0.54f, 0.54f, alpha));
			if (hovered && !disabled)
				bg = ImVec4(1.0f, 0.35f, 0.35f, 0.12f * alpha);
		}

		if (!disabled && hovered && style == 0)
			bg = ImLerp(bg, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		if (disabled)
		{
			bg.w *= 0.55f;
			border.w *= 0.55f;
			text_col = Sakura::Menu::Ui::MutedColor(alpha * 0.5f);
		}

		const ImVec2 button_max(pos.x + size.x, pos.y + size.y);
		dl->AddRectFilled(pos, button_max, ImGui::GetColorU32(bg), 8.0f);
		dl->AddRect(pos, button_max, ImGui::GetColorU32(border), 8.0f, 0, 1.0f);

		ImFont* font = ImGui::GetFont();
		const float font_size = ImGui::GetFontSize();
		const ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
		const float text_x = pos.x + (size.x - text_size.x) * 0.5f;
		const float text_y = pos.y + (size.y - text_size.y) * 0.5f;
		DrawConfigClippedText(dl, font, font_size, ImVec2(text_x, text_y), size.x - 10.0f, text_col, label);
		if (disabled && hovered && disabled_tip)
			ImGui::SetTooltip("%s", disabled_tip);
		ImGui::PopID();
		return clicked;
	}

	void DrawSakuraConfigPanel(const ImVec2& pos, const float width)
	{
		ClampConfigIndices();
		if (Sakura::Config::List.empty())
			return;

		const float panel_h = 408.0f;
		const float left_w = ImClamp(width * 0.41f, 240.0f, 330.0f);
		const float gap = 14.0f;
		const float right_w = width - left_w - gap;
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
		ImFont* body_font = Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : ImGui::GetFont();
		const float body_fs = body_font->FontSize;
		const float small_fs = body_fs * 0.78f;
		const ImU32 text_col = Sakura::Menu::Ui::TextColor(alpha);
		const ImU32 muted_col = Sakura::Menu::Ui::MutedColor(alpha);
		const ImU32 accent_col = Sakura::Menu::Ui::AccentColor(alpha);
		const ImU32 border_col = Sakura::Menu::Ui::BorderColor(alpha);
		const ImU32 card_bg = ImGui::GetColorU32(ImVec4(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha));
		const ImU32 selected_bg = ImGui::GetColorU32(ImVec4(cvar.visual_menu_color_tab_selected[0], cvar.visual_menu_color_tab_selected[1], cvar.visual_menu_color_tab_selected[2], alpha));

		ImGui::PushFont(body_font);
		ImGui::PushID("sakura_config_panel");

		const float list_h = panel_h - 38.0f;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f);
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.125f, 0.098f, 0.149f, 0.35f * alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.227f, 0.157f, 0.220f, alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.30f, 0.21f, 0.29f, alpha));
		ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, accent_col);
		ImGui::SetCursorScreenPos(pos);
		if (ImGui::BeginChild("##sakura_config_list", ImVec2(left_w, list_h), false))
		{
			ImDrawList* cdl = ImGui::GetWindowDrawList();
			const float row_h = 32.0f;
			const float row_w = ImGui::GetContentRegionAvail().x;
			for (int i = 0; i < (int)Sakura::Config::List.size(); ++i)
			{
				ImGui::PushID(i);
				ImGui::SetCursorPos(ImVec2(0.0f, i * row_h));
				const bool clicked = ImGui::InvisibleButton("##sakura_config_row", ImVec2(row_w, row_h));
				const bool hovered = ImGui::IsItemHovered();
				const bool double_clicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
				const ImVec2 row_min = ImGui::GetItemRectMin();
				const ImVec2 row_max = ImGui::GetItemRectMax();
				const bool selected = (i == g_configSelected);
				if (selected)
				{
					cdl->AddRectFilled(row_min, row_max, selected_bg, 6.0f);
					cdl->AddRectFilled(row_min, ImVec2(row_min.x + 3.0f, row_max.y), accent_col, 1.5f);
				}
				else if (hovered)
				{
					cdl->AddRectFilled(row_min, row_max, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.04f * alpha)), 6.0f);
				}

				struct ConfigTag { std::string text; bool primary; };
				std::vector<ConfigTag> tags;
				if (i == Sakura::Config::SelectedConfig)
					tags.push_back({ "Loaded", true });
				if (i == Sakura::Config::DefaultConfig)
					tags.push_back({ "Default", false });

				float tags_width = 0.0f;
				for (const ConfigTag& tag : tags)
					tags_width += body_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, tag.text.c_str()).x + 14.0f;
				if (!tags.empty())
					tags_width += (tags.size() - 1) * 5.0f;

				const float tag_y = row_min.y + (row_h - 17.0f) * 0.5f;
				float tag_x = row_max.x - 8.0f - tags_width;
				for (const ConfigTag& tag : tags)
				{
					const ImVec2 tag_sz = body_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, tag.text.c_str());
					const float tag_w = tag_sz.x + 14.0f;
					const ImVec2 tag_min(tag_x, tag_y);
					const ImVec2 tag_max(tag_x + tag_w, tag_y + 17.0f);
					if (tag.primary)
					{
						cdl->AddRectFilled(tag_min, tag_max, accent_col, 8.5f);
						cdl->AddText(body_font, small_fs, ImVec2(tag_x + 7.0f, tag_y + (17.0f - tag_sz.y) * 0.5f), ImGui::GetColorU32(ImVec4(0.09f, 0.07f, 0.10f, alpha)), tag.text.c_str());
					}
					else
					{
						cdl->AddRect(tag_min, tag_max, border_col, 8.5f, 0, 1.0f);
						cdl->AddText(body_font, small_fs, ImVec2(tag_x + 7.0f, tag_y + (17.0f - tag_sz.y) * 0.5f), muted_col, tag.text.c_str());
					}
					tag_x += tag_w + 5.0f;
				}

				const std::string display = ConfigDisplayName(Sakura::Config::List[i]);
				const float label_max = row_max.x - row_min.x - 22.0f - (tags.empty() ? 0.0f : tags_width + 6.0f);
				const ImVec2 name_size = body_font->CalcTextSizeA(body_fs, FLT_MAX, 0.0f, display.c_str());
				DrawConfigClippedText(cdl, body_font, body_fs, ImVec2(row_min.x + 12.0f, row_min.y + (row_h - name_size.y) * 0.5f), label_max, text_col, display.c_str());

				if (clicked)
				{
					g_configSelected = i;
					g_configDeleteArmed = false;
				}
				if (double_clicked)
				{
					g_configSelected = i;
					LoadConfigAt(i);
				}
				ImGui::PopID();
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleColor(5);
		ImGui::PopStyleVar(3);

		const float input_y = pos.y + panel_h - 30.0f;
		const float create_w = 82.0f;
		const float input_w = left_w - create_w - 8.0f;
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
		ImVec4 frame_bg(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha);
		ImVec4 frame_hover = ImLerp(frame_bg, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(frame_bg));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(frame_hover));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(frame_hover));
		ImGui::PushStyleColor(ImGuiCol_Border, border_col);
		ImGui::PushStyleColor(ImGuiCol_Text, text_col);
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, muted_col);
		ImGui::SetCursorScreenPos(ImVec2(pos.x, input_y));
		ImGui::SetNextItemWidth(input_w);
		ImGui::InputTextWithHint("##sakura_config_new_name", "New config name", g_configNewName, sizeof(g_configNewName));
		if (ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Enter))
			CreateConfigFromInput();
		ImGui::PopStyleColor(6);
		ImGui::PopStyleVar(3);
		if (DrawConfigButton("create", ImVec2(pos.x + input_w + 8.0f, input_y), ImVec2(create_w, 28.0f), "Create", 0, false, alpha))
			CreateConfigFromInput();

		const float right_x = pos.x + left_w + gap;
		dl->AddRectFilled(ImVec2(right_x, pos.y), ImVec2(right_x + right_w, pos.y + panel_h), card_bg, 12.0f);
		const float pad = 16.0f;
		const float rx = right_x + pad;
		const float rw = right_w - pad * 2.0f;
		const int selected = g_configSelected;
		const std::string selected_name = ConfigDisplayName(Sakura::Config::List[selected]);

		const float title_y = pos.y + 14.0f;
		DrawConfigClippedText(dl, body_font, body_fs + 4.0f, ImVec2(rx, title_y), rw, text_col, selected_name.c_str());
		DrawConfigClippedText(dl, body_font, small_fs, ImVec2(rx, title_y + 28.0f), rw, muted_col, g_configStatus.c_str());

		const float load_y = pos.y + 70.0f;
		if (DrawConfigButton("load", ImVec2(rx, load_y), ImVec2(rw, 34.0f), "Load", 1, false, alpha))
			LoadConfigAt(selected);

		const float row1_y = load_y + 42.0f;
		const float half_w = (rw - 8.0f) * 0.5f;
		if (DrawConfigButton("save", ImVec2(rx, row1_y), ImVec2(half_w, 32.0f), "Save current settings", 0, false, alpha))
			SaveConfigAt(selected);
		if (DrawConfigButton("default", ImVec2(rx + half_w + 8.0f, row1_y), ImVec2(half_w, 32.0f), "Make default", 0, false, alpha))
			MakeConfigDefaultAt(selected);

		const float row2_y = row1_y + 40.0f;
		if (DrawConfigButton("reload", ImVec2(rx, row2_y), ImVec2(half_w, 32.0f), "Reload from disk", 0, false, alpha))
			ReloadConfigAt(selected);
		const bool delete_disabled = (selected == Sakura::Config::SelectedConfig || selected == 0);
		const char* delete_label = g_configDeleteArmed ? "Click again to delete" : "Delete";
		const char* delete_tip = selected == Sakura::Config::SelectedConfig ? "Cannot delete the loaded config" : "Cannot delete default.ini";
		if (DrawConfigButton("delete", ImVec2(rx + half_w + 8.0f, row2_y), ImVec2(half_w, 32.0f), delete_label, 2, delete_disabled, alpha, delete_tip))
		{
			if (g_configDeleteArmed)
				DeleteConfigAt(selected);
			else
				g_configDeleteArmed = true;
		}

		const float auto_y = row2_y + 46.0f;
		const float auto_cy = auto_y + 10.0f;
		const float toggle_w = 30.0f;
		const float toggle_h = 16.0f;
		const float toggle_x = rx + rw - toggle_w;
		const char* auto_label = "Auto save the loaded config";
		const ImVec2 auto_text_size = body_font->CalcTextSizeA(body_fs, FLT_MAX, 0.0f, auto_label);
		DrawConfigClippedText(dl, body_font, body_fs, ImVec2(rx, auto_cy - auto_text_size.y * 0.5f), rw - toggle_w - 12.0f, text_col, auto_label);
		ImGui::PushID("auto_save_config");
		ImGui::SetCursorScreenPos(ImVec2(toggle_x - 4.0f, auto_y));
		const bool auto_clicked = ImGui::InvisibleButton("##auto_save_toggle", ImVec2(toggle_w + 8.0f, 20.0f));
		const bool auto_hovered = ImGui::IsItemHovered();
		const ImGuiID auto_id = ImGui::GetItemID();
		if (auto_clicked)
			cvar.misc_auto_config_save = cvar.misc_auto_config_save ? 0.0f : 1.0f;
		const bool auto_on = cvar.misc_auto_config_save != 0.0f;
		static std::map<ImGuiID, float> auto_toggle_anim;
		auto anim_it = auto_toggle_anim.find(auto_id);
		if (anim_it == auto_toggle_anim.end())
			anim_it = auto_toggle_anim.emplace(auto_id, auto_on ? 1.0f : 0.0f).first;
		const float dt = ImMin(ImGui::GetIO().DeltaTime, 0.05f);
		const float anim_k = 1.0f - expf(-20.0f * dt);
		anim_it->second += ((auto_on ? 1.0f : 0.0f) - anim_it->second) * anim_k;
		if (fabsf((auto_on ? 1.0f : 0.0f) - anim_it->second) < 0.0005f)
			anim_it->second = auto_on ? 1.0f : 0.0f;
		const float tv = anim_it->second;
		const ImVec2 toggle_pos(toggle_x, auto_cy - toggle_h * 0.5f);
		ImVec4 col_off(cvar.visual_menu_slider_bg_color[0], cvar.visual_menu_slider_bg_color[1], cvar.visual_menu_slider_bg_color[2], alpha);
		ImVec4 col_on = (ImVec4)Sakura::Menu::GetMenuColor(alpha);
		col_on.w = alpha;
		ImVec4 col_track = ImLerp(col_off, col_on, tv);
		if (auto_hovered)
			col_track = ImLerp(col_track, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		dl->AddRectFilled(toggle_pos, ImVec2(toggle_pos.x + toggle_w, toggle_pos.y + toggle_h), ImGui::GetColorU32(col_track), 8.0f);
		const float knob_x = ImLerp(toggle_pos.x + 8.0f, toggle_pos.x + toggle_w - 8.0f, tv);
		if (tv > 0.01f)
			dl->AddCircleFilled(ImVec2(knob_x, auto_cy), 10.5f, Sakura::Menu::Ui::AccentColor(0.14f * tv * alpha), 20);
		dl->AddCircleFilled(ImVec2(knob_x, auto_cy), 6.0f, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, alpha)), 16);
		ImGui::PopID();

		ImGui::PopID();
		ImGui::PopFont();
	}
}

void Sakura::Menu::Tabs::SakuraTab::Theme()
{
	{
		Sakura::Menu::Widgets::SliderFloat(/*Menu background opacity*/"Menu background opacity", &cvar.visual_menu_bg_opacity, 0.1, 0.5, "%.4f");
	}
	{
		Sakura::Menu::Ui::Custom(DrawMenuPresetRow);
		Sakura::Menu::Ui::Color(/*Main color*/"Main color", (float*)cvar.visual_menu_color, &cvar.rainbow_menu);
		Sakura::Menu::Ui::Color(/*Logo*/"Logo", (float*)cvar.visual_menu_color_logo, nullptr);
		Sakura::Menu::Ui::Color(/*Footer text*/"Footer text", (float*)cvar.visual_menu_color_footer_text, nullptr);
		Sakura::Menu::Ui::Color(/*Header background*/"Header background", (float*)cvar.visual_menu_color_header, nullptr);
		Sakura::Menu::Ui::Color(/*Items background*/"Items background", (float*)cvar.visual_menu_color_items, nullptr);
		Sakura::Menu::Ui::Color(/*Footer background*/"Footer background", (float*)cvar.visual_menu_color_footer, nullptr);
		Sakura::Menu::Ui::Color(/*Widgets background*/"Widgets background", (float*)cvar.visual_menu_color_widgets, nullptr);
		Sakura::Menu::Ui::Color(/*Selected tab background*/"Selected tab background", (float*)cvar.visual_menu_color_tab_selected, nullptr);
		Sakura::Menu::Ui::Color(/*Selected subtab background*/"Selected subtab background", (float*)cvar.visual_menu_color_subtab_selected, nullptr);
		Sakura::Menu::Ui::Color(/*Combo background*/"Combo background", (float*)cvar.visual_menu_combo_bg_color, nullptr);
		Sakura::Menu::Ui::Color(/*Slider background*/"Slider background", (float*)cvar.visual_menu_slider_bg_color, nullptr);
	}
}

void Sakura::Menu::Tabs::SakuraTab::Effects()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable weather*/"Enable weather", &cvar.visual_menu_raining);
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Weather type*/"Weather type",
			&cvar.visual_menu_raining_type,
			/*Snow\0Rain\0*/"Snow\x00Rain\x00");

		Sakura::Menu::Widgets::SliderFloat(/*Particle count*/"Particle count", &cvar.visual_menu_raining_count, 25.f, 500.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Speed multiplier*/"Speed multiplier", &cvar.visual_menu_raining_speed_multipler, 0.3f, 3.0f, "%.1f*");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::SakuraTab::Global()
{
	Sakura::Menu::Ui::Keybind(/*Menu Key*/"Menu Key", &cvar.gui_key, true);
}

void Sakura::Menu::Tabs::SakuraTab::Config()
{
	Sakura::Menu::Ui::Custom(DrawSakuraConfigPanel, 410.0f);
}

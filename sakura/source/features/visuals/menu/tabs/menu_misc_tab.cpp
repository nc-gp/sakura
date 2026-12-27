#include "../../../../client.h"

void Sakura::Menu::Tabs::Misc::Kreedz()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Bunnyhop*/"Bunnyhop", &cvar.kz_bhop, {}, {
			{ "Hold", &cvar.kz_bhop_key },
		});
		Sakura::Menu::Widgets::Checkbox(/*Fast Run*/"Fast Run", &cvar.kz_fast_run, {}, {
			{ "Hold", &cvar.kz_fastrun_key },
		});
		Sakura::Menu::Widgets::Checkbox(/*Ground Strafe*/"Ground Strafe", &cvar.kz_ground_strafe, {}, {
			{ "Hold", &cvar.kz_ground_strafe_key },
		});
		Sakura::Menu::Widgets::Checkbox(/*StandUp Ground Strafe*/"StandUp Ground Strafe", &cvar.kz_sgs);
		Sakura::Menu::Widgets::Checkbox(/*Jump Bug*/"Jump Bug", &cvar.kz_jump_bug, {}, {
			{ "Hold", &cvar.kz_jumpbug_key },
		});
		Sakura::Menu::Widgets::Checkbox(/*Jump Bug Auto*/"Jump Bug Auto", &cvar.kz_jump_bug_auto);
		Sakura::Menu::Widgets::Checkbox(/*Strafe*/"Strafe", &cvar.kz_strafe, {}, {
			{ "Hold", &cvar.kz_strafe_key },
			{ "Toggle", &cvar.kz_strafe_toggle_key },
		});
		Sakura::Menu::Widgets::Checkbox(/*Strafe Perfect Silent*/"Strafe Perfect Silent", &cvar.kz_strafe_psilent);
		Sakura::Menu::Widgets::Checkbox(/*Hns Info Window*/"Hns Info Window", &cvar.kz_show_kz);
		Sakura::Menu::Widgets::Checkbox(/*Frame skip*/"Frame skip", &cvar.misc_skipframes);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Bhop frames on ground*/"Bhop frames on ground", &cvar.kz_bhop_frames_on_ground, 0, 5, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Bhop ideal percentage*/"Bhop ideal percentage", &cvar.kz_bhop_ideal_percentage, 0, 100, "%.0f%%");
		Sakura::Menu::Widgets::SliderFloat(/*SGS Ground origin*/"SGS Ground origin", &cvar.kz_sgs_ground_origin, 2, 30, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Display Info Time*/"Display Info Time", &cvar.kz_display_time, 1, 20, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Frame skip count*/"Frame skip count", &cvar.misc_skipframes_count, 1, 10, "%.0f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Misc::Backtrack()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.misc_fakelatency);
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.misc_backtrack_light, {
			{ "Light", cvar.misc_backtrack_light_color, &cvar.rainbow_backtrack_light },
		});
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Latency*/"Latency", &cvar.misc_fakelatency_amount, 0, 500, "+%.0fms");
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.misc_backtrack_wireframe);
		
		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.misc_backtrack_chams,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "Chams", cvar.misc_backtrack_chams_color, &cvar.rainbow_backtrack_chams },
			});
		
		Sakura::Menu::Widgets::Combo(
			/*Chams Wireframe Type*/"Chams Wireframe Type",
			&cvar.misc_backtrack_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");
		
		if (cvar.misc_backtrack_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.misc_backtrack_wireframe_point_size, 1.f, 5.f, "%.1f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.misc_backtrack_wireframe_line_width, 1.f, 5.f, "%.1f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Misc::Route()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.route_activate);
		Sakura::Menu::Widgets::Checkbox(/*Draw Route*/"Draw Route", &cvar.route_draw, {
			{ "Line", cvar.route_line_color, &cvar.rainbow_route_line },
			{ "Point", cvar.route_point_color, &cvar.rainbow_route_point },
		});
		Sakura::Menu::Widgets::Checkbox(/*Visual While Rushing*/"Visual While Rushing", &cvar.route_draw_visual);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Direction Steps*/"Direction Steps", &cvar.route_direction_step, 1.f, 10.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Jump Steps*/"Jump Steps", &cvar.route_jump_step, 1.f, 10.f, "%.0f");
		
		Sakura::Menu::Widgets::Combo(
			/*Route Mode*/"Route Mode",
			&cvar.route_mode,
			/*Stay in route\0Go after target\0*/"Stay in route\x00Go after target\x00");
		
		ImGui::PopItemWidth();

		ImGui::Spacing();
		ImGui::Spacing();
		ImGui::Spacing();
		ImGui::Spacing();
		ImGui::Spacing();
		ImGui::Spacing();

		Sakura::Menu::Ui::Button(/*Start*/"Start", [] { autoroute.RecordAnyRouteStart();
			Toast::Create(6, /*Recording started!*/"Recording started!"); });

		Sakura::Menu::Ui::Button(/*Stop*/"Stop", [] { autoroute.RecordRouteStop();
			Toast::Create(6, /*Recording stopped!*/"Recording stopped!"); });

		Sakura::Menu::Ui::Button(/*Add Point*/"Add Point", [] { autoroute.AddPoint();
			Toast::Create(3, /*Point added*/"Point added"); });

		Sakura::Menu::Ui::Button(/*Clear*/"Clear", [] { autoroute.ClearAllRoute();
			Toast::Create(3, /*Cleared route*/"Cleared route"); });

		Sakura::Menu::Ui::Button(/*Save*/"Save", [] { autoroute.SaveRoute();
			Toast::Create(3, /*Saved*/"Saved"); });

		Sakura::Menu::Ui::Button(/*Load*/"Load", [] { autoroute.LoadRoute("");
			Toast::Create(3, /*Loaded*/"Loaded"); });
	}
}

void Sakura::Menu::Tabs::Misc::SidChanger()
{
	if (c_Offset.HLType != RENDERTYPE_UNDEFINED)
	{
		Sakura::Menu::Widgets::Combo(
			/*Steam ID Method*/"Steam ID Method",
			&cvar.steamid,
			/*Off\0Auto\0Manual\0Custom\0*/"Off\x00""Auto\x00Manual\x00""Custom\x00");

		switch (static_cast<int>(cvar.steamid))
		{
		case 1:
			Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
				std::string msg = /*Your SID will change automatically*/"Your SID will change automatically";
				ImDrawList* dl = ImGui::GetWindowDrawList();
				ImFont* font = Sakura::Menu::Fonts::titleTabFont;
				float fs = font->FontSize;
				ImVec2 tsz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, msg.c_str());
				dl->AddText(font, fs, ImVec2(pos.x, pos.y + (38.0f - tsz.y) * 0.5f), Sakura::Menu::Ui::TextColor(), msg.c_str());
				dl->AddLine(ImVec2(pos.x, pos.y + 38.5f), ImVec2(pos.x + width, pos.y + 38.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
			}, 39.0f);
			break;
		case 2:
			Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
				ImFont* font = Sakura::Menu::Fonts::titleTabFont;
				float fs = font->FontSize;
				const char* label = /*Hold and drag*/"Hold and drag";
				ImVec2 tsz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
				ImDrawList* dl = ImGui::GetWindowDrawList();
				dl->AddText(font, fs, ImVec2(pos.x, pos.y + (38.0f - tsz.y) * 0.5f), Sakura::Menu::Ui::TextColor(), label);

				float input_w = ImMin(220.0f, ImMax(120.0f, width * 0.58f));
				float input_x = pos.x + width - input_w;
				int steamid[7] = { int(cvar.id1), int(cvar.id2), int(cvar.id3), int(cvar.id4), int(cvar.id5), int(cvar.id6), int(cvar.id7) };
				ImGui::SetCursorScreenPos(ImVec2(input_x, pos.y + 6.0f));
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5, 4));
				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
				ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
				ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.125f, 0.098f, 0.149f, Sakura::Menu::Ui::CurrentAlpha()));
				ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.16f, 0.12f, 0.19f, Sakura::Menu::Ui::CurrentAlpha()));
				ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.18f, 0.13f, 0.20f, Sakura::Menu::Ui::CurrentAlpha()));
				ImGui::PushStyleColor(ImGuiCol_Border, Sakura::Menu::Ui::BorderColor());
				ImGui::PushStyleColor(ImGuiCol_Text, Sakura::Menu::Ui::TextColor());
				ImGui::PushItemWidth(input_w);
				ImGui::DragInt4("##sid_drag", steamid, 1, 0, 35);
				ImGui::PopItemWidth();
				ImGui::PopStyleColor(5);
				ImGui::PopStyleVar(3);

				cvar.id1 = static_cast<float>(steamid[0]);
				cvar.id2 = static_cast<float>(steamid[1]);
				cvar.id3 = static_cast<float>(steamid[2]);
				cvar.id4 = static_cast<float>(steamid[3]);
				cvar.id5 = static_cast<float>(steamid[4]);
				cvar.id6 = static_cast<float>(steamid[5]);
				cvar.id7 = static_cast<float>(steamid[6]);
				if (cvar.id1 > 35 || cvar.id1 < 0) cvar.id1 = 1;
				if (cvar.id2 > 35 || cvar.id2 < 0) cvar.id2 = 2;
				if (cvar.id3 > 35 || cvar.id3 < 0) cvar.id3 = 3;
				if (cvar.id4 > 35 || cvar.id4 < 0) cvar.id4 = 4;
				if (cvar.id5 > 35 || cvar.id5 < 0) cvar.id5 = 5;
				if (cvar.id6 > 35 || cvar.id6 < 0) cvar.id6 = 6;
				if (cvar.id7 > 35 || cvar.id7 < 0) cvar.id7 = 7;

				dl->AddLine(ImVec2(pos.x, pos.y + 38.5f), ImVec2(pos.x + width, pos.y + 38.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
			}, 39.0f);
			break;
		case 3:
			Sakura::Menu::Ui::Input(/*SID:*/"SID:", customSteamId, 7);
			break;
		}
	}
	else
	{
		Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
			std::string msg = /*SID Not Available*/"SID Not Available";
			ImDrawList* dl = ImGui::GetWindowDrawList();
			ImFont* font = Sakura::Menu::Fonts::titleTabFont;
			float fs = font->FontSize;
			ImVec2 tsz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, msg.c_str());
			dl->AddText(font, fs, ImVec2(pos.x, pos.y + (38.0f - tsz.y) * 0.5f), Sakura::Menu::Ui::TextColor(), msg.c_str());
			dl->AddLine(ImVec2(pos.x, pos.y + 38.5f), ImVec2(pos.x + width, pos.y + 38.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
		}, 39.0f);
	}
}

void Sakura::Menu::Tabs::Misc::AntiAFK()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable anti afk*/"Enable anti afk", &cvar.afk_anti);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Time*/"Time", &cvar.afk_time, 3, 90, /*%.0fs*/"%.0fs");
		Sakura::Menu::Widgets::SliderFloat(/*Yaw degree*/"Yaw degree", &cvar.afk_yaw, -45, 45, u8"%.0f�");
		ImGui::PopItemWidth();
	}
}

namespace
{
	struct PlayerListEntry
	{
		int id = 0;
		std::string name;
		bool alive = false;
		bool vip = false;
	};

	constexpr float kPlayerListHeight = 423.0f;

	ImFont* PlayerListRowFont()
	{
		return Sakura::Menu::Fonts::titleTabFont ? Sakura::Menu::Fonts::titleTabFont : ImGui::GetFont();
	}

	ImFont* PlayerListSmallFont()
	{
		return Sakura::Menu::Fonts::defaultFont ? Sakura::Menu::Fonts::defaultFont : PlayerListRowFont();
	}

	ImVec4 PlayerListThemedColor(const float* color, const float alpha)
	{
		return ImVec4(color[0], color[1], color[2], alpha);
	}

	void DrawPlayerListText(ImDrawList* dl, ImFont* font, const float font_size, const ImVec2& pos, const float max_width, const ImU32 color, const char* text)
	{
		if (!text || !text[0] || max_width <= 1.0f)
			return;
		dl->PushClipRect(pos, ImVec2(pos.x + max_width, pos.y + font_size + 4.0f), true);
		dl->AddText(font, font_size, pos, color, text);
		dl->PopClipRect();
	}

	void DrawPlayersPanel(const ImVec2& pos, const float width)
	{
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImFont* row_font = PlayerListRowFont();
		ImFont* small_font = PlayerListSmallFont();
		const float row_fs = row_font->FontSize;
		const float small_fs = small_font->FontSize;

		static const char* kModeLabels[3] = { "Attack all", "On first", "Only On" };
		static const char* kModeHints[3] = {
			"Everyone is a target, whatever the mark.",
			"Players marked On come first. Players marked Off are never attacked.",
			"Only players marked On are attacked.",
		};

		int mode = (int)(cvar.aim_id_mode + 0.5f);
		if (mode < 0 || mode > 2)
			mode = 0;

		// Attack mode segmented control.
		const float mode_y = pos.y;
		const float mode_h = 34.0f;
		const float mode_pad = 3.0f;
		const float mode_gap = 2.0f;
		const float mode_inner_h = mode_h - mode_pad * 2.0f;
		const float mode_btn_w = (width - mode_pad * 2.0f - mode_gap * 2.0f) / 3.0f;
		dl->AddRectFilled(ImVec2(pos.x, mode_y), ImVec2(pos.x + width, mode_y + mode_h), ImGui::GetColorU32(PlayerListThemedColor(cvar.visual_menu_color_widgets, alpha)), 9.0f);

		ImGui::PushID("players_mode");
		for (int i = 0; i < 3; ++i)
		{
			ImGui::PushID(i);
			const ImVec2 bp(pos.x + mode_pad + i * (mode_btn_w + mode_gap), mode_y + mode_pad);
			ImGui::SetCursorScreenPos(bp);
			const bool clicked = ImGui::InvisibleButton("##mode", ImVec2(mode_btn_w, mode_inner_h));
			const bool hovered = ImGui::IsItemHovered();
			const bool selected = (i == mode);
			const ImVec2 bmax(bp.x + mode_btn_w, bp.y + mode_inner_h);
			if (selected)
				dl->AddRectFilled(bp, bmax, Sakura::Menu::Ui::AccentColor(alpha), 6.0f);
			else if (hovered)
				dl->AddRectFilled(bp, bmax, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.05f * alpha)), 6.0f);

			const ImVec2 sz = row_font->CalcTextSizeA(row_fs, FLT_MAX, 0.0f, kModeLabels[i]);
			ImU32 text_col;
			if (selected)
				text_col = ImGui::GetColorU32(ImVec4(0.09f, 0.07f, 0.10f, alpha));
			else if (hovered)
				text_col = Sakura::Menu::Ui::TextColor(alpha);
			else
				text_col = Sakura::Menu::Ui::MutedColor(alpha);
			dl->AddText(row_font, row_fs, ImVec2(bp.x + (mode_btn_w - sz.x) * 0.5f, bp.y + (mode_inner_h - sz.y) * 0.5f), text_col, kModeLabels[i]);
			ImGui::PopID();
			if (clicked)
			{
				cvar.aim_id_mode = (float)i;
				mode = i;
			}
		}
		ImGui::PopID();

		// Mode hint.
		const float hint_y = pos.y + mode_h + 9.0f;
		dl->AddText(small_font, small_fs, ImVec2(pos.x + 2.0f, hint_y), Sakura::Menu::Ui::MutedColor(alpha), kModeHints[mode]);

		const float teams_top = pos.y + mode_h + 10.0f + 16.0f + 12.0f;
		const float footer_h = 42.0f;
		const float footer_top = pos.y + kPlayerListHeight - footer_h;
		const float teams_h = footer_top - 12.0f - teams_top;
		const float heading_h = 20.0f;
		const float rows_top = teams_top + heading_h + 4.0f;
		const float rows_h = teams_h - heading_h - 4.0f;
		const float col_gap = 14.0f;
		const float col_w = (width - col_gap) * 0.5f;

		std::vector<PlayerListEntry> teams[2];
		if (pmove)
		{
			const int local_index = pmove->player_index + 1;
			const int max_clients = g_Engine.GetMaxClients();
			for (int id = 1; id <= max_clients; ++id)
			{
				if (id == local_index)
					continue;
				player_info_s* player = g_Studio.PlayerInfo(id - 1);
				if (!player || lstrlenA(player->name) <= 0)
					continue;

				int team = -1;
				if (g_Player[id].iTeam == TEAM_TT)
					team = 0;
				else if (g_Player[id].iTeam == TEAM_CT)
					team = 1;
				if (team < 0)
					continue;

				PlayerListEntry entry;
				entry.id = id;
				entry.name = player->name;
				entry.alive = g_Player[id].bAliveInScoreTab;
				entry.vip = g_Player[id].bVip;
				teams[team].push_back(entry);
			}
		}

		static const ImVec4 kTeamColors[2] = {
			ImVec4(1.0f, 0.502f, 0.502f, 1.0f),
			ImVec4(0.549f, 0.549f, 1.0f, 1.0f),
		};
		static const char* kTeamNames[2] = { "Terrorists", "Counter-Terrorists" };
		static const char* kMarkLabels[3] = { "Off", "-", "On" };
		static const float kMarkWidths[3] = { 34.0f, 24.0f, 34.0f };
		static const int kMarkValues[3] = { IDHOOK_PLAYER_OFF, IDHOOK_PLAYER_NONE, IDHOOK_PLAYER_ON };

		for (int t = 0; t < 2; ++t)
		{
			const float col_x = pos.x + t * (col_w + col_gap);
			char heading[64];
			snprintf(heading, sizeof(heading), "%s \xC2\xB7 %d", kTeamNames[t], (int)teams[t].size());
			ImVec4 heading_col = kTeamColors[t];
			heading_col.w = alpha;
			const ImVec2 heading_sz = row_font->CalcTextSizeA(row_fs, FLT_MAX, 0.0f, heading);
			dl->AddText(row_font, row_fs, ImVec2(col_x, teams_top + (heading_h - heading_sz.y) * 0.5f), ImGui::GetColorU32(heading_col), heading);

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.125f, 0.098f, 0.149f, 0.35f * alpha));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.227f, 0.157f, 0.220f, alpha));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.30f, 0.21f, 0.29f, alpha));
			ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, Sakura::Menu::Ui::AccentColor(alpha));
			ImGui::SetCursorScreenPos(ImVec2(col_x, rows_top));
			ImGui::PushID(t);
			if (ImGui::BeginChild(t == 0 ? "##players_tt" : "##players_ct", ImVec2(col_w, rows_h), false))
			{
				ImDrawList* cdl = ImGui::GetWindowDrawList();
				ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
				const float row_w = ImGui::GetContentRegionAvail().x;
				const ImVec2 child_pos = ImGui::GetWindowPos();
				const float scroll_y = ImGui::GetScrollY();

				if (teams[t].empty())
					cdl->AddText(small_font, small_fs, ImVec2(child_pos.x + 2.0f, child_pos.y + 8.0f), Sakura::Menu::Ui::MutedColor(alpha), "No players");

				const float row_h = 40.0f;
				for (int i = 0; i < (int)teams[t].size(); ++i)
				{
					const PlayerListEntry& entry = teams[t][i];
					const float row_top = i * row_h;
					const float row_y = child_pos.y + row_top - scroll_y;
					const float name_alpha = alpha * (entry.alive ? 1.0f : 0.45f);
					const float mark_w = 100.0f;
					const float mark_h = 26.0f;
					const float mark_x = row_w - mark_w;
					const float mark_y = row_top + (row_h - mark_h) * 0.5f;
					const ImVec2 mark_min(child_pos.x + mark_x, child_pos.y + mark_y);

					cdl->AddRectFilled(mark_min, ImVec2(mark_min.x + mark_w, mark_min.y + mark_h), ImGui::GetColorU32(PlayerListThemedColor(cvar.visual_menu_color_widgets, alpha)), 7.0f);

					const char* vip_label = "VIP";
					const char* dead_label = "Dead";
					const bool show_vip = entry.vip;
					const bool show_dead = !entry.alive;
					float tags_w = 0.0f;
					if (show_vip)
						tags_w += small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, vip_label).x;
					if (show_dead)
					{
						if (show_vip)
							tags_w += 8.0f;
						tags_w += small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, dead_label).x;
					}

					const float tags_right = child_pos.x + mark_x - 10.0f;
					const float tags_x = tags_right - tags_w;
					float tag_x = tags_x;
					if (show_vip)
					{
						const ImVec2 tag_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, vip_label);
						cdl->AddText(small_font, small_fs, ImVec2(tag_x, row_y + (row_h - tag_sz.y) * 0.5f), Sakura::Menu::Ui::MutedColor(alpha), vip_label);
						tag_x += tag_sz.x + 8.0f;
					}
					if (show_dead)
					{
						const ImVec2 tag_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, dead_label);
						cdl->AddText(small_font, small_fs, ImVec2(tag_x, row_y + (row_h - tag_sz.y) * 0.5f), Sakura::Menu::Ui::MutedColor(alpha), dead_label);
					}

					const float name_max_w = ImMax(20.0f, tags_x - 8.0f - child_pos.x);
					const ImVec2 name_sz = row_font->CalcTextSizeA(row_fs, FLT_MAX, 0.0f, entry.name.c_str());
					DrawPlayerListText(cdl, row_font, row_fs, ImVec2(child_pos.x, row_y + (row_h - name_sz.y) * 0.5f), name_max_w, Sakura::Menu::Ui::TextColor(name_alpha), entry.name.c_str());

					cdl->AddLine(ImVec2(child_pos.x, row_y + row_h - 0.5f), ImVec2(child_pos.x + row_w, row_y + row_h - 0.5f), Sakura::Menu::Ui::RowLineColor(alpha), 1.0f);

					int current_idx = 1;
					if (IdHook::FirstKillPlayer[entry.id] == IDHOOK_PLAYER_OFF)
						current_idx = 0;
					else if (IdHook::FirstKillPlayer[entry.id] == IDHOOK_PLAYER_ON)
						current_idx = 2;

					float seg_x = mark_x + 2.0f;
					const float seg_y = row_top + (row_h - 22.0f) * 0.5f;
					ImGui::PushID(entry.id);
					for (int k = 0; k < 3; ++k)
					{
						ImGui::PushID(k);
						ImGui::SetCursorPos(ImVec2(seg_x, seg_y));
						const bool clicked = ImGui::InvisibleButton("##mark", ImVec2(kMarkWidths[k], 22.0f));
						const bool hovered = ImGui::IsItemHovered();
						const ImVec2 bmin = ImGui::GetItemRectMin();
						const ImVec2 bmax = ImGui::GetItemRectMax();
						if (current_idx == k)
							cdl->AddRectFilled(bmin, bmax, Sakura::Menu::Ui::AccentColor(alpha), 5.0f);
						else if (hovered)
							cdl->AddRectFilled(bmin, bmax, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.07f * alpha)), 5.0f);

						const ImVec2 lsz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, kMarkLabels[k]);
						ImU32 lcol;
						if (current_idx == k)
							lcol = ImGui::GetColorU32(ImVec4(0.09f, 0.07f, 0.10f, alpha));
						else if (hovered)
							lcol = Sakura::Menu::Ui::TextColor(alpha);
						else
							lcol = Sakura::Menu::Ui::MutedColor(alpha);
						cdl->AddText(small_font, small_fs, ImVec2(bmin.x + (kMarkWidths[k] - lsz.x) * 0.5f, bmin.y + (22.0f - lsz.y) * 0.5f), lcol, kMarkLabels[k]);
						if (hovered)
							ImGui::SetTooltip("%s", k == 0 ? "Never attack" : (k == 1 ? "No mark" : "Attack first / only"));
						if (clicked)
							IdHook::FirstKillPlayer[entry.id] = kMarkValues[k];
						ImGui::PopID();
						seg_x += kMarkWidths[k] + 2.0f;
					}
					ImGui::PopID();
				}
				ImGui::SetCursorPos(ImVec2(0.0f, (float)teams[t].size() * row_h));
				ImGui::Dummy(ImVec2(1.0f, 1.0f));
			}
			ImGui::EndChild();
			ImGui::PopID();
			ImGui::PopStyleColor(5);
			ImGui::PopStyleVar(3);
		}

		// Footer.
		dl->AddLine(ImVec2(pos.x, footer_top + 0.5f), ImVec2(pos.x + width, footer_top + 0.5f), Sakura::Menu::Ui::BorderColor(alpha), 1.0f);
		const float footer_cy = footer_top + footer_h * 0.5f;

		int on_count = 0;
		int off_count = 0;
		for (int t = 0; t < 2; ++t)
		{
			for (const PlayerListEntry& entry : teams[t])
			{
				if (IdHook::FirstKillPlayer[entry.id] == IDHOOK_PLAYER_ON)
					on_count++;
				else if (IdHook::FirstKillPlayer[entry.id] == IDHOOK_PLAYER_OFF)
					off_count++;
			}
		}

		ImGui::PushID("players_footer");
		const char* dont_draw_label = "Don't draw players set to Off";
		ImGui::SetCursorScreenPos(ImVec2(pos.x, footer_cy - 14.0f));
		const bool dont_draw = Sakura::Menu::Widgets::LuaCheckbox(dont_draw_label, cvar.visual_idhook_only != 0.0f);
		if (dont_draw != (cvar.visual_idhook_only != 0.0f))
			cvar.visual_idhook_only = dont_draw ? 1.0f : 0.0f;

		const float left_w = 30.0f + 10.0f + row_font->CalcTextSizeA(row_fs, FLT_MAX, 0.0f, dont_draw_label).x;
		const char* clear_label = "Clear marks";
		const ImVec2 clear_sz = row_font->CalcTextSizeA(row_fs, FLT_MAX, 0.0f, clear_label);
		const float clear_w = clear_sz.x + 28.0f;
		const float clear_h = 30.0f;
		const ImVec2 clear_min(pos.x + width - clear_w, footer_cy - clear_h * 0.5f);
		ImGui::SetCursorScreenPos(clear_min);
		const bool clear_clicked = ImGui::InvisibleButton("##players_clear", ImVec2(clear_w, clear_h));
		const bool clear_hovered = ImGui::IsItemHovered();
		if (clear_clicked)
			IdHook::ClearPlayer();

		const ImVec2 clear_max(clear_min.x + clear_w, clear_min.y + clear_h);
		ImVec4 clear_bg = PlayerListThemedColor(cvar.visual_menu_color_widgets, alpha);
		if (clear_hovered)
			clear_bg = ImLerp(clear_bg, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		dl->AddRectFilled(clear_min, clear_max, ImGui::GetColorU32(clear_bg), 8.0f);
		dl->AddRect(clear_min, clear_max, Sakura::Menu::Ui::BorderColor(alpha), 8.0f, 0, 1.0f);
		dl->AddText(row_font, row_fs, ImVec2(clear_min.x + (clear_w - clear_sz.x) * 0.5f, clear_min.y + (clear_h - clear_sz.y) * 0.5f), Sakura::Menu::Ui::TextColor(alpha), clear_label);
		ImGui::PopID();

		char count_buf[64];
		snprintf(count_buf, sizeof(count_buf), "%d On, %d Off", on_count, off_count);
		const ImVec2 count_sz = small_font->CalcTextSizeA(small_fs, FLT_MAX, 0.0f, count_buf);
		const float left_right = pos.x + left_w;
		const float right_left = clear_min.x;
		float count_x = left_right + (right_left - left_right - count_sz.x) * 0.5f;
		if (count_x < left_right + 8.0f)
			count_x = left_right + 8.0f;
		dl->AddText(small_font, small_fs, ImVec2(count_x, footer_cy - count_sz.y * 0.5f), Sakura::Menu::Ui::MutedColor(alpha), count_buf);
	}
}

void Sakura::Menu::Tabs::Misc::PlayerList()
{
	Sakura::Menu::Ui::Custom(DrawPlayersPanel, kPlayerListHeight);
}

void Sakura::Menu::Tabs::Misc::Notify()
{
	ImVec2 windowSize = ImGui::GetIO().DisplaySize;

	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.notifications_enable, {
			{ "Background", cvar.notifications_bg_color },
			{ "Time", cvar.notifications_bg_time_color },
			{ "Text", cvar.notifications_text_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*No background*/"No background", &cvar.notifications_text_only);
		Sakura::Menu::Widgets::Checkbox(/*Missed shot due to spread*/"Missed shot due to spread", &cvar.notifications_missed_shot_spread);

		ImGui::Spacing();
		ImGui::Spacing();

		Sakura::Menu::Widgets::Checkbox(/*Weapon name on pickup*/"Weapon name on pickup", &cvar.visual_weapon_local);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Fade time*/"Fade time", &cvar.notifications_fade, 50.f, 500.f, "%.0fms");
		Sakura::Menu::Widgets::SliderFloat(/*X Position*/"X Position", &cvar.notifications_x, 0.f, windowSize.x, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Y Position*/"Y Position", &cvar.notifications_y, 0.f, windowSize.y, "%.0f");
		
		Sakura::Menu::Ui::Button(/*Center*/"Center", [windowSize] { cvar.notifications_x = windowSize.x / 2;
			cvar.notifications_y = windowSize.y / 2; });
		Sakura::Menu::Ui::Button(/*Test alert*/"Test alert", [] { Toast::Create(3, "Test notification"); });
		Sakura::Menu::Ui::Button(/*Clear alerts*/"Clear alerts", [] { Toast::Clear(); });

		ImGui::PopItemWidth();
	}
}

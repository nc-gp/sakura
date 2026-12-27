#include "../../../../client.h"

char newconfig[256];
int playerSelected;
static int g_loadedConfig = -1;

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

void Sakura::Menu::Tabs::Misc::Keybindings()
{
	Sakura::Menu::Ui::Keybind(/*Menu Key*/"Menu Key", &cvar.gui_key, true);
	Sakura::Menu::Ui::Keybind(/*Bhop Key*/"Bhop Key", &cvar.kz_bhop_key);
	Sakura::Menu::Ui::Keybind(/*Fastrun Key*/"Fastrun Key", &cvar.kz_fastrun_key);
	Sakura::Menu::Ui::Keybind(/*Gstrafe Key*/"Gstrafe Key", &cvar.kz_ground_strafe_key);
	Sakura::Menu::Ui::Keybind(/*Jumpbug Key*/"Jumpbug Key", &cvar.kz_jumpbug_key);
	Sakura::Menu::Ui::Keybind(/*Strafe Key*/"Strafe Key", &cvar.kz_strafe_key);
	Sakura::Menu::Ui::Keybind(/*Strafe Toggle Key*/"Strafe Toggle Key", &cvar.kz_strafe_toggle_key);
	Sakura::Menu::Ui::Keybind(/*Speedhack Key*/"Speedhack Key", &cvar.route_rush_key);
	Sakura::Menu::Ui::Keybind(/*Thirdperson Key*/"Thirdperson Key", &cvar.misc_thirdperson_key);
	Sakura::Menu::Ui::Keybind(/*Legit Fire Key*/"Legit Fire Key", &cvar.legit_key);
	Sakura::Menu::Ui::Keybind(/*Triggerbot Key*/"Triggerbot Key", &cvar.legit_trigger_key);
	Sakura::Menu::Ui::Keybind(/*Rage Auto Fire Key*/"Rage Auto Fire Key", &cvar.rage_auto_fire_key);
}

void Sakura::Menu::Tabs::Misc::Backtrack()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.misc_fakelatency);
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.misc_backtrack_light);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Latency*/"Latency", &cvar.misc_fakelatency_amount, 0, 500, "+%.0fms");
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.misc_backtrack_wireframe);
		
		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.misc_backtrack_chams,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00");
		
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
		Sakura::Menu::Widgets::Checkbox(/*Draw Route*/"Draw Route", &cvar.route_draw);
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

void Sakura::Menu::Tabs::Misc::PlayerList()
{
	Sakura::Menu::Widgets::Checkbox(/*Don't draw on OFF*/"Don't draw on OFF", &cvar.visual_idhook_only);
	switch (static_cast<int>(cvar.aim_id_mode))
	{
	case IDHOOK_ATTACK_ALL:
		Sakura::Menu::Ui::Button(/*Attack all*/"Attack all", [] { IdHook::First_Kill_Mode(); });
		break;
	case IDHOOK_ATTACK_ON_DONT_ATTACK_OFF:
		Sakura::Menu::Ui::Button(/*Attack on first - don't attack off*/"Attack on first - don't attack off", [] { IdHook::First_Kill_Mode(); });
		break;
	case IDHOOK_ATTACK_ON:
		Sakura::Menu::Ui::Button(/*Attack only on*/"Attack only on", [] { IdHook::First_Kill_Mode(); });
		break;
	}
	Sakura::Menu::Ui::Button(/*Clear players*/"Clear players", [] { IdHook::ClearPlayer(); });
	Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
		ImDrawList* dl = ImGui::GetWindowDrawList();
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImGui::SetCursorScreenPos(pos);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 4));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 4));
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.125f, 0.098f, 0.149f, alpha));
		ImGui::PushStyleColor(ImGuiCol_Header, (ImVec4)Sakura::Menu::GetMenuColor(0.39f));
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, (ImVec4)Sakura::Menu::GetMenuColor(0.80f));
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, (ImVec4)Sakura::Menu::GetMenuColor(1.00f));
		if (ImGui::BeginChild("##playerlist_scroll", ImVec2(width, 159.0f), false))
		{
			if (pmove)
			{
				for (int id = 0; id <= g_Engine.GetMaxClients(); id++)
				{
					if (id == pmove->player_index + 1) continue;
					player_info_s* player = g_Studio.PlayerInfo(id - 1);
					if (!player || !(lstrlenA(player->name) > 0)) continue;
					if (g_Player[id].iTeam != TEAM_TT) continue;
					bool is_selected = (playerSelected == id);
					ImGui::PushStyleColor(ImGuiCol_Text, g_Player[id].bAliveInScoreTab ? ImVec4(1.f, 0.5f, 0.5f, 1.f) : ImVec4(1.f, 0.15f, 0.15f, 0.5f));
					if (ImGui::Selectable(player->name, &is_selected)) { playerSelected = -1; IdHook::AddPlayer(id); }
					ImGui::PopStyleColor();
					switch (IdHook::FirstKillPlayer[id])
					{
					case IDHOOK_PLAYER_ON: ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 1.f, 0.5f, 1.f)); ImGui::TextUnformatted(/*[ON]*/"[ON]"); ImGui::PopStyleColor(); break;
					case IDHOOK_PLAYER_OFF: ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.f, 0.f, 1.f)); ImGui::TextUnformatted(/*[OFF]*/"[OFF]"); ImGui::PopStyleColor(); break;
					}
					if (g_Player[id].bVip)
					{
						ImGui::SameLine();
						ImGui::PushFont(Sakura::Menu::Fonts::icons);
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, 1.f));
						ImGui::SetCursorPosX(ImGui::GetCursorPosX() - 5);
						ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5);
						ImGui::TextUnformatted(/*g*/"g");
						ImGui::PopStyleColor();
						ImGui::PopFont();
					}
				}
				for (int id = 0; id <= g_Engine.GetMaxClients(); id++)
				{
					if (id == pmove->player_index + 1) continue;
					player_info_s* player = g_Studio.PlayerInfo(id - 1);
					if (!player || !(lstrlenA(player->name) > 0)) continue;
					if (g_Player[id].iTeam != TEAM_CT) continue;
					bool is_selected = (playerSelected == id);
					ImGui::PushStyleColor(ImGuiCol_Text, g_Player[id].bAliveInScoreTab ? ImVec4(0.5f, 0.5f, 1.f, 1.f) : ImVec4(0.15f, 0.15f, 1.f, 0.5f));
					if (ImGui::Selectable(player->name, &is_selected)) { playerSelected = -1; IdHook::AddPlayer(id); }
					ImGui::PopStyleColor();
					switch (IdHook::FirstKillPlayer[id])
					{
					case IDHOOK_PLAYER_ON: ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 1.f, 0.5f, 1.f)); ImGui::TextUnformatted(/*[ON]*/"[ON]"); ImGui::PopStyleColor(); break;
					case IDHOOK_PLAYER_OFF: ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.f, 0.f, 1.f)); ImGui::TextUnformatted(/*[OFF]*/"[OFF]"); ImGui::PopStyleColor(); break;
					}
					if (g_Player[id].bVip)
					{
						ImGui::SameLine();
						ImGui::PushFont(Sakura::Menu::Fonts::icons);
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, 1.f));
						ImGui::SetCursorPosX(ImGui::GetCursorPosX() - 5);
						ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5);
						ImGui::TextUnformatted(/*g*/"g");
						ImGui::PopStyleColor();
						ImGui::PopFont();
					}
				}
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleColor(4);
		ImGui::PopStyleVar(2);
		dl->AddLine(ImVec2(pos.x, pos.y + 159.5f), ImVec2(pos.x + width, pos.y + 159.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
	}, 160.0f);
}

void Sakura::Menu::Tabs::Misc::Notify()
{
	ImVec2 windowSize = ImGui::GetIO().DisplaySize;

	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.notifications_enable);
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

void Sakura::Menu::Tabs::Misc::NameStealer()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.misc_namestealer);
		Sakura::Menu::Widgets::Checkbox(/*Ignore off players on list*/"Ignore off players on list", &cvar.misc_namestealer_playerlist);
		Sakura::Menu::Widgets::Checkbox(/*Ignore spectators*/"Ignore spectators", &cvar.misc_namestealer_specs);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Time between steal*/"Time between steal", &cvar.misc_namestealer_time, 2.f, 15.f, "%.0fs");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Misc::ChatSpammer()
{
	Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.misc_chatspammer);
	Sakura::Menu::Widgets::SliderFloat(/*Chat spammer time*/"Chat spammer time", &cvar.misc_chatspammer_time, 2.f, 25.f, "%.0fs");
	Sakura::Menu::Ui::Input(/*Message*/"Message", chatspam, 128);
}

void Sakura::Menu::Tabs::Misc::Config()
{
	if (g_loadedConfig < 0)
		g_loadedConfig = Sakura::Config::SelectedConfig;
	Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
		ImDrawList* dl = ImGui::GetWindowDrawList();
		const float alpha = Sakura::Menu::Ui::CurrentAlpha();
		ImGui::SetCursorScreenPos(pos);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 4));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 4));
		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.125f, 0.098f, 0.149f, alpha));
		ImGui::PushStyleColor(ImGuiCol_Header, (ImVec4)Sakura::Menu::GetMenuColor(0.39f));
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, (ImVec4)Sakura::Menu::GetMenuColor(0.80f));
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, (ImVec4)Sakura::Menu::GetMenuColor(1.00f));
		if (ImGui::BeginChild("##configslist_scroll", ImVec2(width, 139.0f), false))
		{
			for (int i = 0; i < (int)Sakura::Config::List.size(); i++)
			{
				bool is_selected = (Sakura::Config::SelectedConfig == i);
				if (ImGui::Selectable(Sakura::Config::List[i].c_str(), &is_selected))
					Sakura::Config::SelectedConfig = i;
				if (Sakura::Config::DefaultConfig == i)
				{
					ImGui::SameLine();
					ImGui::PushFont(Sakura::Menu::Fonts::icons);
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 0.f, 1.f));
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() - 5);
					ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5);
					ImGui::TextUnformatted(/*g*/"g");
					ImGui::PopStyleColor();
					ImGui::PopFont();
				}
				if (g_loadedConfig == i)
				{
					ImGui::SameLine();
					ImGui::PushFont(Sakura::Menu::Fonts::icons);
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.f, 1.f, 0.f, 1.f));
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() - 10);
					ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5);
					ImGui::TextUnformatted(/*h*/"h");
					ImGui::PopStyleColor();
					ImGui::PopFont();
				}
			}
		}
		ImGui::EndChild();
		ImGui::PopStyleColor(4);
		ImGui::PopStyleVar(2);
		dl->AddLine(ImVec2(pos.x, pos.y + 139.5f), ImVec2(pos.x + width, pos.y + 139.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
	}, 140.0f);
	Sakura::Menu::Ui::Input("Config name", newconfig, 256, "type here");
	Sakura::Menu::Ui::Button(/*Create*/"Create", [] {
		std::string e = /*.ini*/".ini";
		std::string temp = newconfig + e;
		Sakura::Config::List.push_back(temp);
		Toast::Create(3, /*Created config %s*/"Created config %s", temp.c_str());
	});
	Sakura::Menu::Ui::Button(/*Load config*/"Load config", [] {
		LoadCvar();
		g_loadedConfig = Sakura::Config::SelectedConfig;
		if (cvar.gui_key < 0 || cvar.gui_key > 254)
			cvar.gui_key = K_INS;
	});
	Sakura::Menu::Ui::Button(/*Save Config*/"Save Config", [] {
		SaveCvar();
		Toast::Create(3, /*Saved config %s*/"Saved config %s", Sakura::Config::List[Sakura::Config::SelectedConfig].c_str());
	});
	Sakura::Menu::Ui::Button(/*Reload Config*/"Reload Config", [] {
		LoadCvar();
		Toast::Create(3, /*Reloaded config %s*/"Reloaded config %s", Sakura::Config::List[Sakura::Config::SelectedConfig].c_str());
	});
	Sakura::Menu::Ui::Button(/*Make Config Default*/"Make Config Default", [] {
		Sakura::Config::DefaultConfig = Sakura::Config::SelectedConfig;
		Sakura::Config::SaveDefault();
		Toast::Create(3, /*Config %s is now default!*/"Config %s is now default!", Sakura::Config::List[Sakura::Config::SelectedConfig].c_str());
	});
	Sakura::Menu::Ui::Button(/*Reload Lua*/"Reload Lua", [] {
		Sakura::Lua::Reload();
		Sakura::Sound::ReInit();
		Toast::Create(3, /*Reloaded LUA*/"Reloaded LUA");
	});
	Sakura::Menu::Ui::Button(/*Unload*/"Unload", [] {
		Sakura::Unloading = true;
	});
	Sakura::Menu::Widgets::Checkbox(/*Auto config save*/"Auto config save", &cvar.misc_auto_config_save);
}

void Sakura::Menu::Tabs::Misc::Information()
{
	Sakura::Menu::Ui::Custom([](const ImVec2& pos, float width) {
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImFont* font = Sakura::Menu::Fonts::defaultFont;
		float fs = font->FontSize;
		float wrap_w = width;
		float y = pos.y + 2.0f;
		const ImU32 col = Sakura::Menu::Ui::TextColor();
		const ImU32 accent = Sakura::Menu::Ui::AccentColor();

		auto paragraph = [&](const std::string& text, float gap_after, ImU32 color)
		{
			ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, wrap_w, text.c_str());
			dl->AddText(font, fs, ImVec2(pos.x, y), color, text.c_str(), nullptr, wrap_w);
			y += sz.y + gap_after;
		};

		std::string p1 = /*Welcome to this information tab!*/"Welcome to this information tab!";
		std::string p2 = std::string(/*While there may not be anything particularly useful in this specific message*/"While there may not be anything particularly useful in this specific message") + " " + /*we would like to provide some context about the creation of this cheat*/"we would like to provide some context about the creation of this cheat";
		std::string p3 = /*It was designed by bitpaper#3408 - and we would like to extend special thanks to:*/"It was designed by bitpaper#3408 - and we would like to extend special thanks to:";
		std::string c1 = std::string(" - ") + /*BloodSharp*/"BloodSharp" + " for his coding expertise";
		std::string c2 = std::string(" - ") + /*Flow of Life#7852*/"Flow of Life#7852" + " for his motivation and inspiration";
		std::string c3 = std::string(" - ") + /*lui1337_#7241*/"lui1337_#7241" + " for his valuable testing and feedback";

		dl->PushClipRect(pos, ImVec2(pos.x + width, pos.y + 209.0f), true);
		paragraph(p1, 4.0f, col);
		paragraph(p2, 10.0f, col);
		paragraph(p3, 8.0f, col);
		paragraph(c1, 4.0f, accent);
		paragraph(c2, 4.0f, accent);
		paragraph(c3, 4.0f, accent);
		dl->PopClipRect();
		dl->AddLine(ImVec2(pos.x, pos.y + 209.5f), ImVec2(pos.x + width, pos.y + 209.5f), Sakura::Menu::Ui::RowLineColor(), 1.0f);
	}, 210.0f);
}

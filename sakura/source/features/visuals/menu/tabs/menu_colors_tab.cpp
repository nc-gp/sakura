#include "../../../../client.h"

void Sakura::Menu::Tabs::Colors::PlayerEsp()
{
	Sakura::Menu::Ui::Color(/*Box TT*/"Box TT", (float*)cvar.visual_box_color_tt, &cvar.rainbow_box_tt);
	Sakura::Menu::Ui::Color(/*Box CT*/"Box CT", (float*)cvar.visual_box_color_ct, &cvar.rainbow_box_ct);
	Sakura::Menu::Ui::Color(/*Skeleton TT*/"Skeleton TT", (float*)cvar.skeleton_player_bone_color_tt, &cvar.rainbow_skeleton_tt);
	Sakura::Menu::Ui::Color(/*Skeleton CT*/"Skeleton CT", (float*)cvar.skeleton_player_bone_color_ct, &cvar.rainbow_skeleton_ct);
	Sakura::Menu::Ui::Color(/*Hitbox TT*/"Hitbox TT", (float*)cvar.skeleton_player_hitbox_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Hitbox CT*/"Hitbox CT", (float*)cvar.skeleton_player_hitbox_color_ct, nullptr);
	Sakura::Menu::Ui::Color(/*Snaplines TT*/"Snaplines TT", (float*)cvar.visual_lines_color_tt, &cvar.rainbow_snaplines_tt);
	Sakura::Menu::Ui::Color(/*Snaplines CT*/"Snaplines CT", (float*)cvar.visual_lines_color_ct, &cvar.rainbow_snaplines_ct);
	Sakura::Menu::Ui::Color(/*Line of Sight*/"Line of Sight", (float*)cvar.visual_line_of_sight_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerSoundEsp()
{
	Sakura::Menu::Ui::Color(/*TT Steps*/"TT Steps", (float*)cvar.visual_sound_steps_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*CT Steps*/"CT Steps", (float*)cvar.visual_sound_steps_color_ct, nullptr);
	Sakura::Menu::Ui::Color(/*No index*/"No index", (float*)cvar.visual_sound_steps_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerChams()
{
	Sakura::Menu::Ui::Color(/*Chams TT*/"Chams TT", (float*)cvar.chams_player_color_tt, &cvar.rainbow_chams_player_tt);
	Sakura::Menu::Ui::Color(/*Chams CT*/"Chams CT", (float*)cvar.chams_player_color_ct, &cvar.rainbow_chams_player_ct);
	Sakura::Menu::Ui::Color(/*Chams TT Behind Wall*/"Chams TT Behind Wall", (float*)cvar.chams_player_wall_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Chams CT Behind Wall*/"Chams CT Behind Wall", (float*)cvar.chams_player_wall_color_ct, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerGlow()
{
	Sakura::Menu::Ui::Color(/*Glow TT*/"Glow TT", (float*)cvar.visual_player_glow_color_tt, &cvar.rainbow_glow_player_tt);
	Sakura::Menu::Ui::Color(/*Glow CT*/"Glow CT", (float*)cvar.visual_player_glow_color_ct, &cvar.rainbow_glow_player_ct);
}

void Sakura::Menu::Tabs::Colors::PlayerLight()
{
	Sakura::Menu::Ui::Color(/*Player Light TT*/"Player Light TT", (float*)cvar.visual_lambert_color_tt, &cvar.rainbow_player_light_tt);
	Sakura::Menu::Ui::Color(/*Player Light CT*/"Player Light CT", (float*)cvar.visual_lambert_color_ct, &cvar.rainbow_player_light_ct);
	Sakura::Menu::Ui::Color(/*Player Dynamic Light TT*/"Player Dynamic Light TT", (float*)cvar.visual_player_dynamiclight_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Player Dynamic Light CT*/"Player Dynamic Light CT", (float*)cvar.visual_player_dynamiclight_color_ct, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerDeathmark()
{
	Sakura::Menu::Ui::Color(/*DeathMark*/"DeathMark", (float*)cvar.visual_deathmark_color, &cvar.rainbow_deathmark_glow);
}

void Sakura::Menu::Tabs::Colors::PlayerBacktrack()
{
	Sakura::Menu::Ui::Color(/*Backtrack Chams*/"Backtrack Chams", (float*)cvar.misc_backtrack_chams_color, &cvar.rainbow_backtrack_chams);
	Sakura::Menu::Ui::Color(/*Backtrack Light*/"Backtrack Light", (float*)cvar.misc_backtrack_light_color, &cvar.rainbow_backtrack_light);
}

void Sakura::Menu::Tabs::Colors::WorldEsp()
{
	Sakura::Menu::Ui::Color(/*Box*/"Box", (float*)cvar.visual_box_world_color, &cvar.rainbow_world_box);
	Sakura::Menu::Ui::Color(/*Bone*/"Bone", (float*)cvar.skeleton_world_bone_color, &cvar.rainbow_world_bone);
	Sakura::Menu::Ui::Color(/*Hitbox*/"Hitbox", (float*)cvar.skeleton_world_hitbox_color, &cvar.rainbow_world_hitbox);
}

void Sakura::Menu::Tabs::Colors::WorldLight()
{
	Sakura::Menu::Ui::Color(/*Light*/"Light", (float*)cvar.visual_lambert_world_color, &cvar.rainbow_world_light);
}

void Sakura::Menu::Tabs::Colors::WorldChams()
{
	Sakura::Menu::Ui::Color(/*Chams*/"Chams", (float*)cvar.chams_world_color, &cvar.rainbow_chams_world);
	Sakura::Menu::Ui::Color(/*Chams behind wall*/"Chams behind wall", (float*)cvar.chams_world_wall_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::WorldMap()
{
	Sakura::Menu::Ui::Color(/*Light*/"Light", (float*)cvar.visual_lightmap_color, &cvar.rainbow_world_maplight, [] { Sakura::Map::mapLighted = false; });
	Sakura::Menu::Ui::Color(/*Fog*/"Fog", (float*)cvar.visual_fog_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::LocalCharacter()
{
	Sakura::Menu::Ui::Color(/*Light*/"Light", (float*)cvar.visual_lambert_color_local, &cvar.rainbow_lambert_local);
	Sakura::Menu::Ui::Color(/*Glow*/"Glow", (float*)cvar.visual_local_glow_color, &cvar.rainbow_local_glow);
	Sakura::Menu::Ui::Color(/*Chams*/"Chams", (float*)cvar.chams_local_color, &cvar.rainbow_chams_local);
}

void Sakura::Menu::Tabs::Colors::LocalRealPosition()
{
	Sakura::Menu::Ui::Color(/*Light*/"Light", (float*)cvar.visual_fakelag_history_local_light_color, &cvar.rainbow_local_history);
	Sakura::Menu::Ui::Color(/*Chams*/"Chams", (float*)cvar.visual_fakelag_history_local_chams_color, &cvar.rainbow_chams_local_fake);
}

void Sakura::Menu::Tabs::Colors::LocalViewModel()
{
	Sakura::Menu::Ui::Color(/*Glow*/"Glow", (float*)cvar.visual_viewmodel_glow_color, &cvar.rainbow_viewmodel_glow);
	Sakura::Menu::Ui::Color(/*Light*/"Light", (float*)cvar.visual_lambert_viewmodel_color, &cvar.rainbow_viewmodel_light);
	Sakura::Menu::Ui::Color(/*Hitbox*/"Hitbox", (float*)cvar.skeleton_view_model_hitbox_color, &cvar.rainbow_viewmodel_hitbox);
	Sakura::Menu::Ui::Color(/*Chams*/"Chams", (float*)cvar.visual_skins_viewmodel_color, &cvar.rainbow_viewmodel);
}

void Sakura::Menu::Tabs::Colors::LocalBulletTrace()
{
	Sakura::Menu::Ui::Color(/*Beam*/"Beam", (float*)cvar.visual_bullet_trace_local_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::LocalGrenadeTrajectory()
{
	Sakura::Menu::Ui::Color(/*Line*/"Line", (float*)cvar.visual_grenade_trajectory_line_color, &cvar.rainbow_grenade_trajectory_line);
	Sakura::Menu::Ui::Color(/*Point*/"Point", (float*)cvar.visual_grenade_trajectory_point_color, &cvar.rainbow_grenade_trajectory_point);
}

void Sakura::Menu::Tabs::Colors::LocalOther()
{
	Sakura::Menu::Ui::Color(/*No Flash*/"No Flash", (float*)cvar.visual_noflash_color, nullptr);
	Sakura::Menu::Ui::Color(/*Crosshair*/"Crosshair", (float*)cvar.visual_crosshair_color, nullptr);
	Sakura::Menu::Ui::Color(/*Hit marker*/"Hit marker", (float*)cvar.visual_hitmarker_color, nullptr);
	Sakura::Menu::Ui::Color(/*Hit damage*/"Hit damage", (float*)cvar.visual_hitmarker_damage_color, nullptr);
	Sakura::Menu::Ui::Color(/*FOV*/"FOV", (float*)cvar.visual_draw_fov_color, nullptr);
	Sakura::Menu::Ui::Color(/*Hud*/"Hud", (float*)cvar.visual_hud_color, &cvar.rainbow_hud);
}

void Sakura::Menu::Tabs::Colors::Route()
{
	Sakura::Menu::Ui::Color(/*Line*/"Line", (float*)cvar.route_line_color, &cvar.rainbow_route_line);
	Sakura::Menu::Ui::Color(/*Point*/"Point", (float*)cvar.route_point_color, &cvar.rainbow_route_point);
}

void Sakura::Menu::Tabs::Colors::Notification()
{
	Sakura::Menu::Ui::Color(/*Background*/"Background", (float*)cvar.notifications_bg_color, nullptr);
	Sakura::Menu::Ui::Color(/*Time background*/"Time background", (float*)cvar.notifications_bg_time_color, nullptr);
	Sakura::Menu::Ui::Color(/*Text*/"Text", (float*)cvar.notifications_text_color, nullptr);
}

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

	void SetPresetColor(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
		dst[3] = 1.0f;
	}

	void ApplyMenuPreset(const MenuThemePreset& p)
	{
		SetPresetColor(cvar.visual_menu_color, p.accent);
		SetPresetColor(cvar.visual_menu_color_header, p.header);
		SetPresetColor(cvar.visual_menu_color_items, p.items);
		SetPresetColor(cvar.visual_menu_color_footer, p.footer);
		SetPresetColor(cvar.visual_menu_color_widgets, p.widgets);
		SetPresetColor(cvar.visual_menu_color_tab_selected, p.tab_selected);
		SetPresetColor(cvar.visual_menu_color_subtab_selected, p.subtab_selected);
		SetPresetColor(cvar.visual_menu_color_logo, p.logo);
		SetPresetColor(cvar.visual_menu_color_footer_text, p.footer_text);
		SetPresetColor(cvar.visual_menu_combo_bg_color, p.combo_bg);
		SetPresetColor(cvar.visual_menu_slider_bg_color, p.slider_bg);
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

	void DrawPresetRow(const ImVec2& pos, const float width)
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
}

void Sakura::Menu::Tabs::Colors::Menu()
{
	Sakura::Menu::Ui::Custom(DrawPresetRow);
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

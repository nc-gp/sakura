#include "../../../../client.h"

void Sakura::Menu::Tabs::Colors::PlayerEsp()
{
	Sakura::Menu::Ui::Color(/*Box TT*/XorStr<0xB2, 7, 0xD516DA9C>("\xF0\xDC\xCC\x95\xE2\xE3" + 0xD516DA9C).s, (float*)cvar.visual_box_color_tt, &cvar.rainbow_box_tt);
	Sakura::Menu::Ui::Color(/*Box CT*/XorStr<0x53, 7, 0x9E4A92EB>("\x11\x3B\x2D\x76\x14\x0C" + 0x9E4A92EB).s, (float*)cvar.visual_box_color_ct, &cvar.rainbow_box_ct);
	Sakura::Menu::Ui::Color(/*Skeleton TT*/XorStr<0x1D, 12, 0xF91F26A1>("\x4E\x75\x7A\x4C\x44\x56\x4C\x4A\x05\x72\x73" + 0xF91F26A1).s, (float*)cvar.skeleton_player_bone_color_tt, &cvar.rainbow_skeleton_tt);
	Sakura::Menu::Ui::Color(/*Skeleton CT*/XorStr<0xEC, 12, 0xD47352A4>("\xBF\x86\x8B\x83\x95\x85\x9D\x9D\xD4\xB6\xA2" + 0xD47352A4).s, (float*)cvar.skeleton_player_bone_color_ct, &cvar.rainbow_skeleton_ct);
	Sakura::Menu::Ui::Color(/*Hitbox TT*/XorStr<0x0F, 10, 0x2D550465>("\x47\x79\x65\x70\x7C\x6C\x35\x42\x43" + 0x2D550465).s, (float*)cvar.skeleton_player_hitbox_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Hitbox CT*/XorStr<0xE2, 10, 0x063744E4>("\xAA\x8A\x90\x87\x89\x9F\xC8\xAA\xBE" + 0x063744E4).s, (float*)cvar.skeleton_player_hitbox_color_ct, nullptr);
	Sakura::Menu::Ui::Color(/*Snaplines TT*/XorStr<0x5C, 13, 0x6ECA0EE1>("\x0F\x33\x3F\x2F\x0C\x08\x0C\x06\x17\x45\x32\x33" + 0x6ECA0EE1).s, (float*)cvar.visual_lines_color_tt, &cvar.rainbow_snaplines_tt);
	Sakura::Menu::Ui::Color(/*Snaplines CT*/XorStr<0xC3, 13, 0xFEA1FF12>("\x90\xAA\xA4\xB6\xAB\xA1\xA7\xAF\xB8\xEC\x8E\x9A" + 0xFEA1FF12).s, (float*)cvar.visual_lines_color_ct, &cvar.rainbow_snaplines_ct);
	Sakura::Menu::Ui::Color(/*Line of Sight*/XorStr<0x62, 14, 0xE4266453>("\x2E\x0A\x0A\x00\x46\x08\x0E\x49\x39\x02\x0B\x05\x1A" + 0xE4266453).s, (float*)cvar.visual_line_of_sight_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerSoundEsp()
{
	Sakura::Menu::Ui::Color(/*TT Steps*/XorStr<0x26, 9, 0xE3867BED>("\x72\x73\x08\x7A\x5E\x4E\x5C\x5E" + 0xE3867BED).s, (float*)cvar.visual_sound_steps_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*CT Steps*/XorStr<0x89, 9, 0xCFBC6731>("\xCA\xDE\xAB\xDF\xF9\xEB\xFF\xE3" + 0xCFBC6731).s, (float*)cvar.visual_sound_steps_color_ct, nullptr);
	Sakura::Menu::Ui::Color(/*No index*/XorStr<0x09, 9, 0xBE3404AB>("\x47\x65\x2B\x65\x63\x6A\x6A\x68" + 0xBE3404AB).s, (float*)cvar.visual_sound_steps_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerChams()
{
	Sakura::Menu::Ui::Color(/*Chams TT*/XorStr<0x79, 9, 0x0AB783C4>("\x3A\x12\x1A\x11\x0E\x5E\x2B\xD4" + 0x0AB783C4).s, (float*)cvar.chams_player_color_tt, &cvar.rainbow_chams_player_tt);
	Sakura::Menu::Ui::Color(/*Chams CT*/XorStr<0x88, 9, 0x2824772A>("\xCB\xE1\xEB\xE6\xFF\xAD\xCD\xDB" + 0x2824772A).s, (float*)cvar.chams_player_color_ct, &cvar.rainbow_chams_player_ct);
	Sakura::Menu::Ui::Color(/*Chams TT Behind Wall*/XorStr<0x20, 21, 0x51517B53>("\x63\x49\x43\x4E\x57\x05\x72\x73\x08\x6B\x4F\x43\x45\x43\x4A\x0F\x67\x50\x5E\x5F" + 0x51517B53).s, (float*)cvar.chams_player_wall_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Chams CT Behind Wall*/XorStr<0xB9, 21, 0xEC072509>("\xFA\xD2\xDA\xD1\xCE\x9E\xFC\x94\xE1\x80\xA6\xAC\xAC\xA8\xA3\xE8\x9E\xAB\xA7\xA0" + 0xEC072509).s, (float*)cvar.chams_player_wall_color_ct, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerGlow()
{
	Sakura::Menu::Ui::Color(/*Glow TT*/XorStr<0xE9, 8, 0xF7E88370>("\xAE\x86\x84\x9B\xCD\xBA\xBB" + 0xF7E88370).s, (float*)cvar.visual_player_glow_color_tt, &cvar.rainbow_glow_player_tt);
	Sakura::Menu::Ui::Color(/*Glow CT*/XorStr<0x91, 8, 0xC2FF6E86>("\xD6\xFE\xFC\xE3\xB5\xD5\xC3" + 0xC2FF6E86).s, (float*)cvar.visual_player_glow_color_ct, &cvar.rainbow_glow_player_ct);
}

void Sakura::Menu::Tabs::Colors::PlayerLight()
{
	Sakura::Menu::Ui::Color(/*Player Light TT*/XorStr<0x27, 16, 0x412FC83B>("\x77\x44\x48\x53\x4E\x5E\x0D\x62\x46\x57\x59\x46\x13\x60\x61" + 0x412FC83B).s, (float*)cvar.visual_lambert_color_tt, &cvar.rainbow_player_light_tt);
	Sakura::Menu::Ui::Color(/*Player Light CT*/XorStr<0x1B, 16, 0x87E80DB4>("\x4B\x70\x7C\x67\x7A\x52\x01\x6E\x4A\x43\x4D\x52\x07\x6B\x7D" + 0x87E80DB4).s, (float*)cvar.visual_lambert_color_ct, &cvar.rainbow_player_light_ct);
	Sakura::Menu::Ui::Color(/*Player Dynamic Light TT*/XorStr<0xEB, 24, 0xC716C441>("\xBB\x80\x8C\x97\x8A\x82\xD1\xB6\x8A\x9A\x94\x9B\x9E\x9B\xD9\xB6\x92\x9B\x95\x8A\xDF\x54\x55" + 0xC716C441).s, (float*)cvar.visual_player_dynamiclight_color_tt, nullptr);
	Sakura::Menu::Ui::Color(/*Player Dynamic Light CT*/XorStr<0xD3, 24, 0x0B7BFEA4>("\x83\xB8\xB4\xAF\xB2\xAA\xF9\x9E\xA2\xB2\xBC\xB3\xB6\x83\xC1\xAE\x8A\x83\x8D\x92\xC7\xAB\xBD" + 0x0B7BFEA4).s, (float*)cvar.visual_player_dynamiclight_color_ct, nullptr);
}

void Sakura::Menu::Tabs::Colors::PlayerDeathmark()
{
	Sakura::Menu::Ui::Color(/*DeathMark*/XorStr<0x0A, 10, 0x2A869D9F>("\x4E\x6E\x6D\x79\x66\x42\x71\x63\x79" + 0x2A869D9F).s, (float*)cvar.visual_deathmark_color, &cvar.rainbow_deathmark_glow);
}

void Sakura::Menu::Tabs::Colors::PlayerBacktrack()
{
	Sakura::Menu::Ui::Color(/*Backtrack Chams*/XorStr<0x7A, 16, 0x4ECADB53>("\x38\x1A\x1F\x16\x0A\x0D\xE1\xE2\xE9\xA3\xC7\xED\xE7\xEA\xFB" + 0x4ECADB53).s, (float*)cvar.misc_backtrack_chams_color, &cvar.rainbow_backtrack_chams);
	Sakura::Menu::Ui::Color(/*Backtrack Light*/XorStr<0xDC, 16, 0x58536407>("\x9E\xBC\xBD\xB4\x94\x93\x83\x80\x8F\xC5\xAA\x8E\x8F\x81\x9E" + 0x58536407).s, (float*)cvar.misc_backtrack_light_color, &cvar.rainbow_backtrack_light);
}

void Sakura::Menu::Tabs::Colors::WorldEsp()
{
	Sakura::Menu::Ui::Color(/*Box*/XorStr<0xBE, 4, 0xCA847FA1>("\xFC\xD0\xB8" + 0xCA847FA1).s, (float*)cvar.visual_box_world_color, &cvar.rainbow_world_box);
	Sakura::Menu::Ui::Color(/*Bone*/XorStr<0x07, 5, 0xD6EB1C61>("\x45\x67\x67\x6F" + 0xD6EB1C61).s, (float*)cvar.skeleton_world_bone_color, &cvar.rainbow_world_bone);
	Sakura::Menu::Ui::Color(/*Hitbox*/XorStr<0xFE, 7, 0x12024F73>("\xB6\x96\x74\x63\x6D\x7B" + 0x12024F73).s, (float*)cvar.skeleton_world_hitbox_color, &cvar.rainbow_world_hitbox);
}

void Sakura::Menu::Tabs::Colors::WorldLight()
{
	Sakura::Menu::Ui::Color(/*Light*/XorStr<0xCF, 6, 0x38942E67>("\x83\xB9\xB6\xBA\xA7" + 0x38942E67).s, (float*)cvar.visual_lambert_world_color, &cvar.rainbow_world_light);
}

void Sakura::Menu::Tabs::Colors::WorldChams()
{
	Sakura::Menu::Ui::Color(/*Chams*/XorStr<0xBD, 6, 0x4CB09395>("\xFE\xD6\xDE\xAD\xB2" + 0x4CB09395).s, (float*)cvar.chams_world_color, &cvar.rainbow_chams_world);
	Sakura::Menu::Ui::Color(/*Chams behind wall*/XorStr<0x5F, 18, 0x96EBBD42>("\x1C\x08\x00\x0F\x10\x44\x07\x03\x0F\x01\x07\x0E\x4B\x1B\x0C\x02\x03" + 0x96EBBD42).s, (float*)cvar.chams_world_wall_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::WorldMap()
{
	Sakura::Menu::Ui::Color(/*Light*/XorStr<0x71, 6, 0x2F4784ED>("\x3D\x1B\x14\x1C\x01" + 0x2F4784ED).s, (float*)cvar.visual_lightmap_color, &cvar.rainbow_world_maplight, [] { Sakura::Map::mapLighted = false; });
	Sakura::Menu::Ui::Color(/*Fog*/XorStr<0x66, 4, 0xC4A2F49E>("\x20\x08\x0F" + 0xC4A2F49E).s, (float*)cvar.visual_fog_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::LocalCharacter()
{
	Sakura::Menu::Ui::Color(/*Light*/XorStr<0x37, 6, 0x7E7A89B8>("\x7B\x51\x5E\x52\x4F" + 0x7E7A89B8).s, (float*)cvar.visual_lambert_color_local, &cvar.rainbow_lambert_local);
	Sakura::Menu::Ui::Color(/*Glow*/XorStr<0xCF, 5, 0x85A49477>("\x88\xBC\xBE\xA5" + 0x85A49477).s, (float*)cvar.visual_local_glow_color, &cvar.rainbow_local_glow);
	Sakura::Menu::Ui::Color(/*Chams*/XorStr<0x0B, 6, 0x6D55F241>("\x48\x64\x6C\x63\x7C" + 0x6D55F241).s, (float*)cvar.chams_local_color, &cvar.rainbow_chams_local);
}

void Sakura::Menu::Tabs::Colors::LocalRealPosition()
{
	Sakura::Menu::Ui::Color(/*Light*/XorStr<0xDB, 6, 0x63529ACD>("\x97\xB5\xBA\xB6\xAB" + 0x63529ACD).s, (float*)cvar.visual_fakelag_history_local_light_color, &cvar.rainbow_local_history);
	Sakura::Menu::Ui::Color(/*Chams*/XorStr<0xD1, 6, 0xD80DACB1>("\x92\xBA\xB2\xB9\xA6" + 0xD80DACB1).s, (float*)cvar.visual_fakelag_history_local_chams_color, &cvar.rainbow_chams_local_fake);
}

void Sakura::Menu::Tabs::Colors::LocalViewModel()
{
	Sakura::Menu::Ui::Color(/*Glow*/XorStr<0x8D, 5, 0x2C257997>("\xCA\xE2\xE0\xE7" + 0x2C257997).s, (float*)cvar.visual_viewmodel_glow_color, &cvar.rainbow_viewmodel_glow);
	Sakura::Menu::Ui::Color(/*Light*/XorStr<0x03, 6, 0x7FFE6A0A>("\x4F\x6D\x62\x6E\x73" + 0x7FFE6A0A).s, (float*)cvar.visual_lambert_viewmodel_color, &cvar.rainbow_viewmodel_light);
	Sakura::Menu::Ui::Color(/*Hitbox*/XorStr<0xC0, 7, 0xD86639BC>("\x88\xA8\xB6\xA1\xAB\xBD" + 0xD86639BC).s, (float*)cvar.skeleton_view_model_hitbox_color, &cvar.rainbow_viewmodel_hitbox);
	Sakura::Menu::Ui::Color(/*Chams*/XorStr<0x19, 6, 0xD765A620>("\x5A\x72\x7A\x71\x6E" + 0xD765A620).s, (float*)cvar.visual_skins_viewmodel_color, &cvar.rainbow_viewmodel);
}

void Sakura::Menu::Tabs::Colors::LocalBulletTrace()
{
	Sakura::Menu::Ui::Color(/*Beam*/XorStr<0x19, 5, 0x4E5871EF>("\x5B\x7F\x7A\x71" + 0x4E5871EF).s, (float*)cvar.visual_bullet_trace_local_color, nullptr);
}

void Sakura::Menu::Tabs::Colors::LocalGrenadeTrajectory()
{
	Sakura::Menu::Ui::Color(/*Line*/XorStr<0xF5, 5, 0x478F3C23>("\xB9\x9F\x99\x9D" + 0x478F3C23).s, (float*)cvar.visual_grenade_trajectory_line_color, &cvar.rainbow_grenade_trajectory_line);
	Sakura::Menu::Ui::Color(/*Point*/XorStr<0x48, 6, 0x896CF243>("\x18\x26\x23\x25\x38" + 0x896CF243).s, (float*)cvar.visual_grenade_trajectory_point_color, &cvar.rainbow_grenade_trajectory_point);
}

void Sakura::Menu::Tabs::Colors::LocalOther()
{
	Sakura::Menu::Ui::Color(/*No Flash*/XorStr<0xAB, 9, 0x5CDB91B9>("\xE5\xC3\x8D\xE8\xC3\xD1\xC2\xDA" + 0x5CDB91B9).s, (float*)cvar.visual_noflash_color, nullptr);
	Sakura::Menu::Ui::Color(/*Crosshair*/XorStr<0xB7, 10, 0x4F0DEACD>("\xF4\xCA\xD6\xC9\xC8\xD4\xDC\xD7\xCD" + 0x4F0DEACD).s, (float*)cvar.visual_crosshair_color, nullptr);
	Sakura::Menu::Ui::Color(/*FOV*/XorStr<0x90, 4, 0x4F4E320A>("\xD6\xDE\xC4" + 0x4F4E320A).s, (float*)cvar.visual_draw_fov_color, nullptr);
	Sakura::Menu::Ui::Color(/*Hud*/XorStr<0x74, 4, 0x516254A4>("\x3C\x00\x12" + 0x516254A4).s, (float*)cvar.visual_hud_color, &cvar.rainbow_hud);
}

void Sakura::Menu::Tabs::Colors::Route()
{
	Sakura::Menu::Ui::Color(/*Line*/XorStr<0xFC, 5, 0xD9835BAD>("\xB0\x94\x90\x9A" + 0xD9835BAD).s, (float*)cvar.route_line_color, &cvar.rainbow_route_line);
	Sakura::Menu::Ui::Color(/*Point*/XorStr<0x6C, 6, 0xA7474319>("\x3C\x02\x07\x01\x04" + 0xA7474319).s, (float*)cvar.route_point_color, &cvar.rainbow_route_point);
}

void Sakura::Menu::Tabs::Colors::Notification()
{
	Sakura::Menu::Ui::Color(/*Background*/XorStr<0x36, 11, 0xE9D69822>("\x74\x56\x5B\x52\x5D\x49\x53\x48\x50\x5B" + 0xE9D69822).s, (float*)cvar.notifications_bg_color, nullptr);
	Sakura::Menu::Ui::Color(/*Time background*/XorStr<0xEA, 16, 0x9ED588DB>("\xBE\x82\x81\x88\xCE\x8D\x91\x92\x99\x94\x86\x9A\x83\x99\x9C" + 0x9ED588DB).s, (float*)cvar.notifications_bg_time_color, nullptr);
	Sakura::Menu::Ui::Color(/*Text*/XorStr<0x0C, 5, 0x8DD2D691>("\x58\x68\x76\x7B" + 0x8DD2D691).s, (float*)cvar.notifications_text_color, nullptr);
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
	Sakura::Menu::Ui::Color(/*Main color*/XorStr<0xA5, 11, 0x2CFC34DB>("\xE8\xC7\xCE\xC6\x89\xC9\xC4\xC0\xC2\xDC" + 0x2CFC34DB).s, (float*)cvar.visual_menu_color, &cvar.rainbow_menu);
	Sakura::Menu::Ui::Color(/*Logo*/XorStr<0x0F, 5, 0x8FDB2C7C>("\x43\x7F\x76\x7D" + 0x8FDB2C7C).s, (float*)cvar.visual_menu_color_logo, nullptr);
	Sakura::Menu::Ui::Color(/*Footer text*/XorStr<0x69, 12, 0x51773C8B>("\x2F\x05\x04\x18\x08\x1C\x4F\x04\x14\x0A\x07" + 0x51773C8B).s, (float*)cvar.visual_menu_color_footer_text, nullptr);
	Sakura::Menu::Ui::Color(/*Header background*/XorStr<0xD2, 18, 0xF8BBAC10>("\x9A\xB6\xB5\xB1\xB3\xA5\xF8\xBB\xBB\xB8\xB7\xBA\xAC\xB0\x95\x8F\x86" + 0xF8BBAC10).s, (float*)cvar.visual_menu_color_header, nullptr);
	Sakura::Menu::Ui::Color(/*Items background*/XorStr<0xF3, 17, 0x48853CA1>("\xBA\x80\x90\x9B\x84\xD8\x9B\x9B\x98\x97\x9A\x8C\x90\x75\x6F\x66" + 0x48853CA1).s, (float*)cvar.visual_menu_color_items, nullptr);
	Sakura::Menu::Ui::Color(/*Footer background*/XorStr<0x6F, 18, 0x1CB3DEC0>("\x29\x1F\x1E\x06\x16\x06\x55\x14\x16\x1B\x12\x1D\x09\x13\x08\x10\x1B" + 0x1CB3DEC0).s, (float*)cvar.visual_menu_color_footer, nullptr);
	Sakura::Menu::Ui::Color(/*Widgets background*/XorStr<0x27, 19, 0xA13329FE>("\x70\x41\x4D\x4D\x4E\x58\x5E\x0E\x4D\x51\x52\x59\x54\x46\x5A\x43\x59\x5C" + 0xA13329FE).s, (float*)cvar.visual_menu_color_widgets, nullptr);
	Sakura::Menu::Ui::Color(/*Selected tab background*/XorStr<0x96, 24, 0xC177A2DE>("\xC5\xF2\xF4\xFC\xF9\xEF\xF9\xF9\xBE\xEB\xC1\xC3\x82\xC1\xC5\xC6\xCD\xC0\xDA\xC6\xDF\xC5\xC8" + 0xC177A2DE).s, (float*)cvar.visual_menu_color_tab_selected, nullptr);
	Sakura::Menu::Ui::Color(/*Selected subtab background*/XorStr<0x0A, 27, 0x348EA17B>("\x59\x6E\x60\x68\x6D\x7B\x75\x75\x32\x60\x61\x77\x62\x76\x7A\x39\x78\x7A\x7F\x76\x79\x6D\x4F\x54\x4C\x47" + 0x348EA17B).s, (float*)cvar.visual_menu_color_subtab_selected, nullptr);
	Sakura::Menu::Ui::Color(/*Combo background*/XorStr<0x2C, 17, 0x66ACF5BA>("\x6F\x42\x43\x4D\x5F\x11\x50\x52\x57\x5E\x51\x45\x57\x4C\x54\x5F" + 0x66ACF5BA).s, (float*)cvar.visual_menu_combo_bg_color, nullptr);
	Sakura::Menu::Ui::Color(/*Slider background*/XorStr<0x18, 18, 0x7363B53A>("\x4B\x75\x73\x7F\x79\x6F\x3E\x7D\x41\x42\x49\x44\x56\x4A\x53\x49\x4C" + 0x7363B53A).s, (float*)cvar.visual_menu_slider_bg_color, nullptr);
}

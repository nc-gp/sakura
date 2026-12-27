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
}

void Sakura::Menu::Tabs::Visuals::PlayerEsp()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Box*/"Box", &cvar.visual_box, {
			{ "TT", cvar.visual_box_color_tt, &cvar.rainbow_box_tt },
			{ "CT", cvar.visual_box_color_ct, &cvar.rainbow_box_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*Static box*/"Static box", &cvar.visual_box_static);
		Sakura::Menu::Widgets::Checkbox(/*Health*/"Health", &cvar.visual_health);
		Sakura::Menu::Widgets::Checkbox(/*Name*/"Name", &cvar.visual_name);
		Sakura::Menu::Widgets::Checkbox(/*Reload*/"Reload", &cvar.visual_reload_bar);
		Sakura::Menu::Widgets::Checkbox(/*Vip*/"Vip", &cvar.visual_vip);
		Sakura::Menu::Widgets::Checkbox(/*Model Name*/"Model Name", &cvar.visual_model);
		Sakura::Menu::Widgets::Checkbox(/*Skeleton*/"Skeleton", &cvar.skeleton_player_bone, {
			{ "TT", cvar.skeleton_player_bone_color_tt, &cvar.rainbow_skeleton_tt },
			{ "CT", cvar.skeleton_player_bone_color_ct, &cvar.rainbow_skeleton_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*HitBox*/"HitBox", &cvar.skeleton_player_hitbox, {
			{ "TT", cvar.skeleton_player_hitbox_color_tt },
			{ "CT", cvar.skeleton_player_hitbox_color_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*Snaplines*/"Snaplines", &cvar.visual_lines, {
			{ "TT", cvar.visual_lines_color_tt, &cvar.rainbow_snaplines_tt },
			{ "CT", cvar.visual_lines_color_ct, &cvar.rainbow_snaplines_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*Weapon Name*/"Weapon Name", &cvar.visual_weapon);
		Sakura::Menu::Widgets::Checkbox(/*Bullet Trace*/"Bullet Trace", &cvar.visual_bullet_trace);
		Sakura::Menu::Widgets::Checkbox(/*Line of Sight*/"Line of Sight", &cvar.visual_line_of_sight, {
			{ "Line of Sight", cvar.visual_line_of_sight_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*Teammates*/"Teammates", &cvar.visual_visual_team);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Snaplines Thickness*/"Snaplines Thickness", &cvar.visual_lines_thickness, 1.f, 10.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Line of Sight Distance*/"Line of Sight Distance", &cvar.visual_line_of_sight_distance, 20.f, 1000.f, "%.0f");
		Sakura::Menu::Widgets::Combo(
			/*Box Type*/"Box Type",
			&cvar.visual_box_type,
			/*Box\0Corners\0Coal\0*/"Box\x00""Corners\x00""Coal\x00");
		Sakura::Menu::Widgets::SliderFloat(/*Box fill opacity*/"Box fill opacity", &cvar.visual_box_fill, 0.f, 100.f, "%.0f%%");


		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::PlayerChams()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Chams Wall*/"Chams Wall", &cvar.chams_player_wall, {
			{ "TT", cvar.chams_player_wall_color_tt },
			{ "CT", cvar.chams_player_wall_color_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.chams_player_wireframe);
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.chams_player,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "TT", cvar.chams_player_color_tt, &cvar.rainbow_chams_player_tt },
				{ "CT", cvar.chams_player_color_ct, &cvar.rainbow_chams_player_ct },
			});

		Sakura::Menu::Widgets::Combo(
			/*Wireframe Type*/"Wireframe Type",
			&cvar.chams_player_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");

		if (cvar.chams_player_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.chams_player_wireframe_point_size, 1.f, 5.f, "%.1f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.chams_player_wireframe_line_width, 1.f, 5.f, "%.1f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::PlayerGlow()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable glow*/"Enable glow", &cvar.visual_player_glow, {
			{ "TT", cvar.visual_player_glow_color_tt, &cvar.rainbow_glow_player_tt },
			{ "CT", cvar.visual_player_glow_color_ct, &cvar.rainbow_glow_player_ct },
		});
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Glow thickness*/"Glow thickness", &cvar.visual_player_glow_thickness, 12.f, 64.f, "%.0f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::PlayerDynamicLight()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable light*/"Enable light", &cvar.visual_lambert, {
			{ "TT", cvar.visual_lambert_color_tt, &cvar.rainbow_player_light_tt },
			{ "CT", cvar.visual_lambert_color_ct, &cvar.rainbow_player_light_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*Enable dlight*/"Enable dlight", &cvar.visual_player_dynamiclight, {
			{ "TT", cvar.visual_player_dynamiclight_color_tt },
			{ "CT", cvar.visual_player_dynamiclight_color_ct },
		});
		Sakura::Menu::Widgets::Checkbox(/*DLight Impulse*/"DLight Impulse", &cvar.visual_player_dynamiclight_fading);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*DLight Radius*/"DLight Radius", &cvar.visual_player_dynamiclight_radius, 1.f, 100.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*DLight Impulse Fading speed*/"DLight Impulse Fading speed", &cvar.visual_player_dynamiclight_fading_speed, 1.f, 50.f, "%.0f");
		ImGui::PopItemWidth();
	}

}

void Sakura::Menu::Tabs::Visuals::PlayerSoundEsp()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable sound esp*/"Enable sound esp", &cvar.visual_sound_steps, {
			{ "TT", cvar.visual_sound_steps_color_tt },
			{ "CT", cvar.visual_sound_steps_color_ct },
			{ "World", cvar.visual_sound_steps_color },
		});
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Segments*/"Segments", &cvar.visual_sound_steps_segments, 4.f, 100.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Segment thickness*/"Segment thickness", &cvar.visual_sound_steps_segment_thickness, 0.1f, 5.0f, "%.1f");
		Sakura::Menu::Widgets::SliderFloat(/*Radius*/"Radius", &cvar.visual_sound_steps_radius, 5.f, 45.f, "%.0f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalCharacter()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.visual_lambert_local, {
			{ "Light", cvar.visual_lambert_color_local, &cvar.rainbow_lambert_local },
		});
		Sakura::Menu::Widgets::Checkbox(/*Glow*/"Glow", &cvar.visual_local_glow, {
			{ "Glow", cvar.visual_local_glow_color, &cvar.rainbow_local_glow },
		});
		Sakura::Menu::Widgets::Checkbox(/*Third person*/"Third person", &cvar.visual_chase_cam, {}, {
			{ "Toggle", &cvar.misc_thirdperson_key },
		});
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::SliderFloat(/*Glow thickness*/"Glow thickness", &cvar.visual_local_glow_thickness, 4.f, 64.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Third person Back*/"Third person Back", &cvar.visual_chase_back, 25.f, 125.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Third person Up*/"Third person Up", &cvar.visual_chase_up, 0.f, 100.f, "%.0f");
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.chams_local_wireframe);

		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.chams_local,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "Chams", cvar.chams_local_color, &cvar.rainbow_chams_local },
			});

		Sakura::Menu::Widgets::Combo(
			/*Chams Wireframe Mode*/"Chams Wireframe Mode",
			&cvar.chams_local_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");

		if (cvar.chams_local_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.chams_local_wireframe_point_size, 1.f, 5.f, "%.0f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.chams_local_wireframe_line_width, 1.f, 5.f, "%.0f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalRealPosition()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.visual_fakelag_history_local);
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.visual_fakelag_history_local_light, {
			{ "Light", cvar.visual_fakelag_history_local_light_color, &cvar.rainbow_local_history },
		});
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.visual_fakelag_history_local_wireframe);
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.visual_fakelag_history_local_chams,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "Chams", cvar.visual_fakelag_history_local_chams_color, &cvar.rainbow_chams_local_fake },
			});

		Sakura::Menu::Widgets::Combo(
			/*Wireframe Type*/"Wireframe Type",
			&cvar.visual_fakelag_history_local_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");

		if (cvar.visual_fakelag_history_local_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.visual_fakelag_history_local_wireframe_point_size, 1.f, 5.f, "%.1f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.visual_fakelag_history_local_wireframe_line_width, 1.f, 5.f, "%.1f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalWeapon()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.visual_lambert_viewmodel, {
			{ "Light", cvar.visual_lambert_viewmodel_color, &cvar.rainbow_viewmodel_light },
		});
		Sakura::Menu::Widgets::Checkbox(/*Glow*/"Glow", &cvar.visual_viewmodel_glow, {
			{ "Glow", cvar.visual_viewmodel_glow_color, &cvar.rainbow_viewmodel_glow },
		});
		Sakura::Menu::Widgets::Checkbox(/*HitBox*/"HitBox", &cvar.skeleton_view_model_hitbox, {
			{ "Hitbox", cvar.skeleton_view_model_hitbox_color, &cvar.rainbow_viewmodel_hitbox },
		});
		Sakura::Menu::Widgets::Checkbox(/*No animation*/"No animation", &cvar.visual_weapon_noanim);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Field of View*/"Field of View", &cvar.visual_viewmodel_fov, 0, 50, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Glow Thickness*/"Glow Thickness", &cvar.visual_viewmodel_glow_thickness, 1, 8, "%.0f");
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.chams_view_model_wireframe);

		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.chams_view_model,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "Chams", cvar.visual_skins_viewmodel_color, &cvar.rainbow_viewmodel },
			});

		Sakura::Menu::Widgets::Combo(
			/*Chams Wireframe Type*/"Chams Wireframe Type",
			&cvar.chams_view_model_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");

		if (cvar.chams_view_model_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.chams_view_model_wireframe_point_size, 1.f, 5.f, "%.1f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.chams_view_model_wireframe_line_width, 1.f, 5.f, "%.1f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalBulletTrace()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable bullet trace*/"Enable bullet trace", &cvar.visual_bullet_trace_local, {
			{ "Beam", cvar.visual_bullet_trace_local_color },
		});
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Bullet Trace Thickness*/"Bullet Trace Thickness", &cvar.visual_bullet_trace_local_thickness, 0.1, 3.f, "%.1f");
		Sakura::Menu::Widgets::SliderFloat(/*Bullet Trace Life*/"Bullet Trace Life", &cvar.visual_bullet_trace_local_liveness, 0.1f, 3.f, "%.1fs");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalGrenadeTrajectory()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable grenade trajectory*/"Enable grenade trajectory", &cvar.visual_grenade_trajectory, {
			{ "Line", cvar.visual_grenade_trajectory_line_color, &cvar.rainbow_grenade_trajectory_line },
			{ "Point", cvar.visual_grenade_trajectory_point_color, &cvar.rainbow_grenade_trajectory_point },
		});
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Trace type*/"Trace type",
			&cvar.visual_tg_type,
			/*Line\0Line & points\0*/"Line\x00Line & points\x00");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalAntiScreenshot()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable anti screenshot*/"Enable anti screenshot", &cvar.antiss_active);
		Sakura::Menu::Widgets::Checkbox(/*Minmodels command*/"Minmodels command", &cvar.antiss_minmodels);
	}
	{
		ImGui::PushItemWidth(-1);

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::LocalAdditions()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Draw FOV*/"Draw FOV", &cvar.visual_draw_fov, {
			{ "FOV", cvar.visual_draw_fov_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*Crosshair*/"Crosshair", &cvar.visual_crosshair, {
			{ "Crosshair", cvar.visual_crosshair_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*Colored hud*/"Colored hud", &cvar.visual_hud, {
			{ "HUD", cvar.visual_hud_color, &cvar.rainbow_hud },
		});
		Sakura::Menu::Widgets::Checkbox(/*Visual no spread*/"Visual no spread", &cvar.rage_no_spread_visual);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Visual no spread strength*/"Visual no spread strength", &cvar.rage_no_spread_visual_strength, 0.1f, 3.f, "%.2f*");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::Sound()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Fire sounds volume*/"Fire sounds volume", &cvar.misc_fire_sounds);
		Sakura::Menu::Widgets::Checkbox(/*Enable kill sound*/"Enable kill sound", &cvar.radio_kill_sound);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Fire sounds volume*/"Fire sounds volume", &cvar.misc_fire_sounds_volume, 0, 100, "%.0f%%");
		Sakura::Menu::Widgets::SliderFloat(/*Fire sounds pitch*/"Fire sounds pitch", &cvar.misc_fire_sounds_pitch, 1, 200, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Kill sound volume*/"Kill sound volume", &cvar.radio_kill_volume, 0.f, 100, "%.0f%%");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::Radar()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable radar*/"Enable radar", &cvar.radar);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Zoom*/"Zoom", &cvar.radar_zoom, 1, 10, "%.1f");
		Sakura::Menu::Widgets::SliderFloat(/*Point size*/"Point size", &cvar.radar_point_size, 5, 25, "%.1f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::WorldEsp()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Box*/"Box", &cvar.visual_box_world, {
			{ "Box", cvar.visual_box_world_color, &cvar.rainbow_world_box },
		});
		Sakura::Menu::Widgets::Checkbox(/*Model Name*/"Model Name", &cvar.visual_model_world);
		Sakura::Menu::Widgets::Checkbox(/*Owner Name*/"Owner Name", &cvar.visual_name_world);
		Sakura::Menu::Widgets::Checkbox(/*Bone*/"Bone", &cvar.skeleton_world_bone, {
			{ "Bone", cvar.skeleton_world_bone_color, &cvar.rainbow_world_bone },
		});
		Sakura::Menu::Widgets::Checkbox(/*Hitbox*/"Hitbox", &cvar.skeleton_world_hitbox, {
			{ "Hitbox", cvar.skeleton_world_hitbox_color, &cvar.rainbow_world_hitbox },
		});
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Box Type*/"Box Type",
			&cvar.visual_box_world_type,
			/*Box\0Corners\0Coal\0*/"Box\x00""Corners\x00""Coal\x00");
		Sakura::Menu::Widgets::SliderFloat(/*Box fill opacity*/"Box fill opacity", &cvar.visual_box_world_fill, 0.f, 100.f, "%.0f%%");


		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::WorldLight()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.visual_lambert_world, {
			{ "Light", cvar.visual_lambert_world_color, &cvar.rainbow_world_light },
		});
	}
	{

	}
}

void Sakura::Menu::Tabs::Visuals::WorldChams()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Chams Wall*/"Chams Wall", &cvar.chams_world_wall, {
			{ "Wall", cvar.chams_world_wall_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*Chams Wireframe*/"Chams Wireframe", &cvar.chams_world_wireframe);
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Chams*/"Chams",
			&cvar.chams_world,
			/*Off\0Material\0Texture\0Flat\0*/"Off\x00Material\x00Texture\x00""Flat\x00",
			{
				{ "Chams", cvar.chams_world_color, &cvar.rainbow_chams_world },
			});

		Sakura::Menu::Widgets::Combo(
			/*Chams Wireframe Type*/"Chams Wireframe Type",
			&cvar.chams_world_wireframe_mode,
			/*Lines\0Points\0*/"Lines\x00Points\x00");

		if (cvar.chams_world_wireframe_mode)
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe point size*/"Wireframe point size", &cvar.chams_world_wireframe_point_size, 1.f, 5.f, "%.1f");
		else
			Sakura::Menu::Widgets::SliderFloat(/*Wireframe line width*/"Wireframe line width", &cvar.chams_world_wireframe_line_width, 1.f, 5.f, "%.1f");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::WorldMap()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Light*/"Light", &cvar.visual_lightmap, {
			{ "Light", cvar.visual_lightmap_color, &cvar.rainbow_world_maplight, [] { Sakura::Map::mapLighted = false; } },
		});
		Sakura::Menu::Widgets::Checkbox(/*Fog*/"Fog", &cvar.visual_fog, {
			{ "Fog", cvar.visual_fog_color },
		});
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Fog density*/"Fog density", &cvar.visual_fog_density, 1.f, 60.f, "%.0f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::DeathMarks()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.visual_deathmark_enable, {
			{ "Deathmark", cvar.visual_deathmark_color, &cvar.rainbow_deathmark_glow },
		});
		Sakura::Menu::Widgets::Checkbox(/*Glow*/"Glow", &cvar.visual_deathmark_glow);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Stays*/"Stays", &cvar.visual_deathmark_seconds, 0.f, 8.f, "%.0fs");
		Sakura::Menu::Widgets::SliderFloat(/*Transparency*/"Transparency", &cvar.visual_deathmark_transparency, 0.f, 128.f, "%.0f");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::Skins()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Sky*/"Sky", &cvar.visual_sky);
		Sakura::Menu::Widgets::Checkbox(/*Player*/"Player", &cvar.visual_skins_player);
		Sakura::Menu::Widgets::Checkbox(/*Player Weapon*/"Player Weapon", &cvar.visual_skins_player_weapon);
		Sakura::Menu::Widgets::Checkbox(/*Player Backweapon*/"Player Backweapon", &cvar.visual_skins_player_backweapon);
		Sakura::Menu::Widgets::Checkbox(/*Player Backpack*/"Player Backpack", &cvar.visual_skins_backpack);
		Sakura::Menu::Widgets::Checkbox(/*Player Thighpack*/"Player Thighpack", &cvar.visual_skins_thighpack);
		Sakura::Menu::Widgets::Checkbox(/*View Model Weapon*/"View Model Weapon", &cvar.visual_skins_viewmodel);
		Sakura::Menu::Widgets::Checkbox(/*View Model Hands*/"View Model Hands", &cvar.visual_skins_viewmodel_hands);
		Sakura::Menu::Widgets::Checkbox(/*Bullet Shell*/"Bullet Shell", &cvar.visual_skins_bullet_shell);
		Sakura::Menu::Widgets::Checkbox(/*World*/"World", &cvar.visual_skins_world);
		Sakura::Menu::Widgets::Checkbox(/*Chicken*/"Chicken", &cvar.visual_skins_chicken);
	}
	{
		Sakura::Menu::Ui::Button(/*Reload Textures*/"Reload Textures", [] { loadtexturemodel = true; });
		Sakura::Menu::Ui::Button(/*Reload Sky Texture*/"Reload Sky Texture", [] { Sakura::Sky::skyTextureLoaded = false; });
	}
}

void Sakura::Menu::Tabs::Visuals::Removals()
{
	{

		Sakura::Menu::Widgets::Checkbox(/*No Flash*/"No Flash", &cvar.visual_noflash_enable, {
			{ "No Flash", cvar.visual_noflash_color },
		});
		Sakura::Menu::Widgets::Checkbox(/*No Hands*/"No Hands", &cvar.visual_skins_viewmodel_nohands);
		Sakura::Menu::Widgets::Checkbox(/*No Smoke*/"No Smoke", &cvar.visual_nosmoke);
		Sakura::Menu::Widgets::Checkbox(/*No Scope*/"No Scope", &cvar.visual_remove_scope);
		Sakura::Menu::Widgets::Checkbox(/*No teammates*/"No teammates", &cvar.visual_dont_render_players);

		Sakura::Menu::Widgets::Checkbox(/*Hud Clear*/"Hud Clear", &cvar.visual_hud_clear);
		Sakura::Menu::Widgets::Checkbox(/*Block motd*/"Block motd", &cvar.misc_block_motd);
	}
	{
		ImGui::PushItemWidth(-1);

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Visuals::Other()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable raining*/"Enable raining", &cvar.visual_menu_raining);
	}
	{
		ImGui::PushItemWidth(-1);

		Sakura::Menu::Widgets::Combo(
			/*Raining type*/"Raining type",
			&cvar.visual_menu_raining_type,
			/*Snow\0Rain\0*/"Snow\x00Rain\x00");

		Sakura::Menu::Widgets::SliderFloat(/*Raining count*/"Raining count", &cvar.visual_menu_raining_count, 25.f, 500.f, "%.0f");
		Sakura::Menu::Widgets::SliderFloat(/*Raining speed multipler*/"Raining speed multipler", &cvar.visual_menu_raining_speed_multipler, 0.3f, 3.0f, "%.1f*");
		Sakura::Menu::Widgets::SliderFloat(/*Menu background opacity*/"Menu background opacity", &cvar.visual_menu_bg_opacity, 0.1, 0.5, "%.4f");
		ImGui::PopItemWidth();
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
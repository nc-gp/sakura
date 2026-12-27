#include "../../../../client.h"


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
}
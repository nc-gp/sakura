#include "../../../../client.h"

void Sakura::Menu::Tabs::Legit::Aimbot()
{
	if (Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section))
	{
		{
			Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].active, {}, {
				{ "Fire", &cvar.legit_key },
			});
			Sakura::Menu::Widgets::Checkbox(/*Aim Team*/"Aim Team", &cvar.legit_team);
			Sakura::Menu::Widgets::Checkbox(/*Bypass Trace*/"Bypass Trace", &cvar.bypass_trace_legit);
			Sakura::Menu::Widgets::Checkbox(/*Draw Aim*/"Draw Aim", &cvar.legit_draw_aim);
			Sakura::Menu::Widgets::Checkbox(/*Humanize*/"Humanize", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].humanize);
			Sakura::Menu::Widgets::Checkbox(/*Flash check*/"Flash check", &cvar.legit_flashcheck);
			Sakura::Menu::Widgets::Checkbox("Demochecker bypass", &cvar.legit_demochecker_bypass);

			if (cvar.menu_legit_global_section == 1)
			{
				Sakura::Menu::Widgets::Checkbox(/*Fast zoom*/"Fast zoom", &cvar.legit_fastzoom);

				if (cvar.menu_legit_sub_section == 0 || cvar.menu_legit_sub_section == 1)
					Sakura::Menu::Widgets::Checkbox(/*Fast switch*/"Fast switch", &cvar.misc_fastswitch);
			}
		}
		{
			ImGui::PushItemWidth(-1);
			Sakura::Menu::Widgets::SliderFloat(/*FOV*/"FOV", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].fov, 0.f, 45.f, "%.0f");
			Sakura::Menu::Widgets::SliderFloat(/*Smooth*/"Smooth", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].speed_in_attack, 0.f, 250.f, "%.0f");
			Sakura::Menu::Widgets::SliderFloat(/*Auto Aim Speed*/"Auto Aim Speed", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].speed, 0.f, 100.f, "%.0f");
			Sakura::Menu::Widgets::SliderFloat(/*Block Attack After Kill*/"Block Attack After Kill", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].block_attack_after_kill, 0.f, 1000.f, "%.0fms");
			Sakura::Menu::Widgets::SliderFloat(/*Reaction Time*/"Reaction Time", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].reaction_time, 0.f, 1000.f, "%.0fms");
			Sakura::Menu::Widgets::SliderFloat(/*Speed Scale FOV*/"Speed Scale FOV", &cvar.legit[Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].speed_scale_fov, 0.f, 100.f, "%.0f%%");
			Sakura::Menu::Widgets::SliderFloat(/*Flash check*/"Flash check", &cvar.legit_flashcheck_percentage, 0.f, 100.f, "%.0f%%");
			
			//if (cvar.menu_legit_sub_section == 0 || cvar.menu_legit_sub_section == 1)
			//	Sakura::Menu::Widgets::SliderFloat(/*Fast switch delay*/"Fast switch delay", &cvar.misc_fastswitch_delay, 0, 200, "%.0fms");


			ImGui::PopItemWidth();
		}
	}
}

void Sakura::Menu::Tabs::Legit::Triggerbot()
{
	if (CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section))
	{
		{
			Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_active, {}, {
				{ "Toggle", &cvar.legit_trigger_key },
			});
			Sakura::Menu::Widgets::Checkbox(/*Trigger Team*/"Trigger Team", &cvar.legit_trigger_team);
			Sakura::Menu::Widgets::Checkbox(/*Bypass Trace*/"Bypass Trace", &cvar.bypass_trace_trigger);
			Sakura::Menu::Widgets::Checkbox(/*Draw Aim*/"Draw Aim", &cvar.legit_trigger_draw_aim);
			Sakura::Menu::Widgets::Checkbox(/*Only Zoom*/"Only Zoom", &cvar.legit_trigger_only_zoom);
			Sakura::Menu::Widgets::Checkbox(/*Wall*/"Wall", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_wall);
			Sakura::Menu::Widgets::Checkbox(/*Hull Trace (UC Style)*/"Hull Trace (UC Style)", &cvar.legit_trigger_hull_trace);
		}
		{
			ImGui::PushItemWidth(-1);
			if (!cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_shot_type)
			{
				Sakura::Menu::Widgets::SliderFloat(/*Count*/"Count", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_shot_count, 1.f, 5.f, "%.0f");
			}
			Sakura::Menu::Widgets::SliderFloat(/*Fire Delay*/"Fire Delay", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_delay_shot, 0.f, 1000.f, "%.0fms");
			if (cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_shot_type)
			{
				Sakura::Menu::Widgets::SliderFloat(/*Random Max*/"Random Max", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_random_max, 2.f, 5.f, "%.0f");
			}

			Sakura::Menu::Widgets::Combo(
				/*Fire Type*/"Fire Type",
				&cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_shot_type,
				/*Count\0Random\0*/"Count\x00Random\x00");
			
			Sakura::Menu::Widgets::Combo(
				/*Accuracy Boost*/"Accuracy Boost",
				&cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].trigger_accuracy,
				/*None\0Recoil\0Recoil / Spread\0*/"None\x00Recoil\x00Recoil / Spread\x00");
			

			ImGui::PopItemWidth();
		}
	}
}

void Sakura::Menu::Tabs::Legit::PerfectSilent()
{
	if (CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section))
	{
		{
			Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent_enable);
			Sakura::Menu::Widgets::Checkbox(/*Enable no spread*/"Enable no spread", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent_spread);
			Sakura::Menu::Widgets::Checkbox("Draw FOV", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent_draw_fov);
			//Sakura::Menu::Widgets::Checkbox(/*Auto shoot*/"Auto shoot", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent_autoshoot);
		}
		{
			ImGui::PushItemWidth(-1);
			Sakura::Menu::Widgets::SliderFloat("FOV", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent_fov, 0.f, 3.f, "%.1f");
			//Sakura::Menu::Widgets::SliderFloat(/*Attack speed*/"Attack speed", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].perfect_silent, 0.f, 100.f, "%.0f");
			ImGui::PopItemWidth();
		}
	}
}

void Sakura::Menu::Tabs::Legit::Hitboxes()
{
	if (CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section))
	{
		{
			ImGui::BeginListBox(/*Selected hitboxes*/"Selected hitboxes", ImVec2(250, -1));
			{

			}
			ImGui::EndListBox();
		}
		{
			ImGui::Text(/*The more hitboxes you will select - the more fps will be eaten during aiming process.*/"The more hitboxes you will select - the more fps will be eaten during aiming process.");
		}
	}
}

void Sakura::Menu::Tabs::Legit::Knifebot()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.knifebot_active);
		Sakura::Menu::Widgets::Checkbox(/*Knife Team*/"Knife Team", &cvar.knifebot_team);
		Sakura::Menu::Widgets::Checkbox(/*Bypass Trace*/"Bypass Trace", &cvar.bypass_trace_knife);
		Sakura::Menu::Widgets::Checkbox(/*Draw Aim*/"Draw Aim", &cvar.knifebot_draw_aim);
		Sakura::Menu::Widgets::Checkbox(/*Silent*/"Silent", &cvar.knifebot_silent);
		Sakura::Menu::Widgets::Checkbox(/*Perfect Silent*/"Perfect Silent", &cvar.knifebot_perfect_silent);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Field Of View*/"Field Of View", &cvar.knifebot_fov, 0.f, 180.f, "%.1f");
		if (cvar.knifebot_attack == 0)
		{
			Sakura::Menu::Widgets::SliderFloat(/*Slash Distance*/"Slash Distance", &cvar.knifebot_attack_distance, 0.f, 100.f, "%.0f");
		}
		if (cvar.knifebot_attack == 1)
		{
			Sakura::Menu::Widgets::SliderFloat(/*Stab Distance*/"Stab Distance", &cvar.knifebot_attack2_distance, 0.f, 100.f, "%.0f");
		
		}

		Sakura::Menu::Widgets::Combo(
			/*Knife Attack Method*/"Knife Attack Method",
			&cvar.knifebot_attack,
			/*Slash\0Stab\0*/"Slash\x00Stab\x00");

		Sakura::Menu::Widgets::Combo(/*Hitbox*/"Hitbox",
			&cvar.knifebot_hitbox,
			/*Belt\0Left thigh\0Left tibia\0Left foot\0Right thigh\0Right tibia\0Right foot\0Stomach\0Lower chest\0Upper chest\0Neck\0Head\0Left shoulder\0Left elbow\0Left arm\0Left hand\0Right shoulder\0Right elbow\0Right arm\0Right hand\0*/"Belt\x00Left thigh\x00Left tibia\x00Left foot\x00Right thigh\x00Right tibia\x00Right foot\x00Stomach\x00Lower chest\x00Upper chest\x00Neck\x00Head\x00Left shoulder\x00Left elbow\x00Left arm\x00Left hand\x00Right shoulder\x00Right elbow\x00Right arm\x00Right hand\x00");
		
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Legit::Recoil()
{
	if (Sakura::Menu::CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section))
	{
		{
			ImGui::PushItemWidth(-1);
			Sakura::Menu::Widgets::SliderFloat(/*Pitch*/"Pitch", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].recoil_compensation_pitch, 0.f, 100.f, "%.0f%%");
			Sakura::Menu::Widgets::SliderFloat(/*Yaw*/"Yaw", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].recoil_compensation_yaw, 0.f, 100.f, "%.0f%%");
			Sakura::Menu::Widgets::SliderFloat(/*Additional Fov Percent*/"Additional Fov Percent", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].recoil_compensation_fov, 0.f, 150.f, "%.0f%%");
			Sakura::Menu::Widgets::SliderFloat(/*Additional Smooth Percent*/"Additional Smooth Percent", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].recoil_compensation_smooth, 0.f, 150.f, "%.0f%%");
			Sakura::Menu::Widgets::SliderFloat(/*After Shoots*/"After Shoots", &cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].recoil_compensation_after_shots_fired, 0.f, 10.f, "%.0f");
			ImGui::PopItemWidth();
		}
		{
			ImGui::PushItemWidth(-1);

			Sakura::Menu::Widgets::Combo(
				/*Accuracy Boost*/"Accuracy Boost",
				&cvar.legit[CheckWeapon(cvar.menu_legit_global_section, cvar.menu_legit_sub_section)].accuracy,
				/*Off\0Aiming\0Recoil\0Recoil / Spread\0*/"Off\x00""Aiming\x00Recoil\x00Recoil / Spread\x00");

			ImGui::PopItemWidth();
		}
	}
}
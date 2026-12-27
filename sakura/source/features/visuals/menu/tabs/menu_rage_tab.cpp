#include "../../../../client.h"

void Sakura::Menu::Tabs::Rage::Aimbot()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.rage_active);

		Sakura::Menu::Widgets::Checkbox(/*Aim Team*/"Aim Team", &cvar.rage_team);
		Sakura::Menu::Widgets::Checkbox(/*Always Fire Manual*/"Always Fire Manual", &cvar.rage_always_fire);

		if (!cvar.rage_always_fire) 
			Sakura::Menu::Widgets::Checkbox(/*Auto Fire*/"Auto Fire", &cvar.rage_auto_fire);

		Sakura::Menu::Widgets::Checkbox(/*Bypass Trace*/"Bypass Trace", &cvar.bypass_trace_rage);
		Sakura::Menu::Widgets::Checkbox(/*Draw Aim*/"Draw Aim", &cvar.rage_draw_aim);
		Sakura::Menu::Widgets::Checkbox(/*Perfect Silent*/"Perfect Silent", &cvar.rage_perfect_silent);
		Sakura::Menu::Widgets::Checkbox(/*Silent Aim*/"Silent Aim", &cvar.rage_silent);
		Sakura::Menu::Widgets::Checkbox(/*Shield Attack*/"Shield Attack", &cvar.rage_shield_attack);
		Sakura::Menu::Widgets::Checkbox(/*Wall*/"Wall", &cvar.rage_wall);
		Sakura::Menu::Widgets::Checkbox(/*Tapping mode*/"Tapping mode", &cvar.rage_tapping_mode);
		Sakura::Menu::Widgets::Checkbox(/*No spread*/"No spread", &cvar.rage_no_spread);
		Sakura::Menu::Widgets::Checkbox(/*No recoil*/"No recoil", &cvar.rage_no_recoil);
		Sakura::Menu::Widgets::Checkbox(/*Missed shot due to spread*/"Missed shot due to spread", &cvar.rage_missed_shot_alert);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*FOV*/"FOV", &cvar.rage_fov, 0.0f, 180.0f, "%.0f");
		if (!cvar.rage_always_fire)
		{
			Sakura::Menu::Widgets::SliderFloat(/*Fire Delay*/"Fire Delay", &cvar.rage[g_Local.weapon.m_iWeaponID].rage_delay_shot, 0.0f, 1000.f, "%.0fms");
			if (!cvar.rage[g_Local.weapon.m_iWeaponID].rage_shot_type)
			{
				Sakura::Menu::Widgets::SliderFloat(/*Count*/"Count", &cvar.rage[g_Local.weapon.m_iWeaponID].rage_shot_count, 1.f, 5.f, "%.0f");
			}
			if (cvar.rage[g_Local.weapon.m_iWeaponID].rage_shot_type)
			{
				Sakura::Menu::Widgets::SliderFloat(/*Random Max*/"Random Max", &cvar.rage[g_Local.weapon.m_iWeaponID].rage_random_max, 2.f, 5.f, "%.0f");
			}
			
			Sakura::Menu::Widgets::Combo(
				/*Fire Type*/"Fire Type",
				&cvar.rage[g_Local.weapon.m_iWeaponID].rage_shot_type,
				/*Count\0Random\0*/"Count\x00Random\x00");
		}
		
		Sakura::Menu::Widgets::Combo(
			/*Knife Attack Method*/"Knife Attack Method",
			&cvar.rage_knife_attack,
			/*Slash\0Stab\0*/"Slash\x00Stab\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Target Selection*/"Target Selection",
			&cvar.rage_target_selection,
			/*Field of view\0Distance\0Cycle\0*/"Field of view\x00""Distance\x00""Cycle\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Spread Method*/"Spread Method",
			&cvar.rage_nospread_method,
			/*Pitch / Yaw\0Roll\0*/"Pitch / Yaw\x00Roll\x00");
		
		
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Rage::AntiAim()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.rage_antiaim_active);
		Sakura::Menu::Widgets::Checkbox(/*Roll*/"Roll", &cvar.aa_roll_active);
		Sakura::Menu::Widgets::Checkbox(/*Custom Jitter Yaw*/"Custom Jitter Yaw", &cvar.aa_yaw_jitter_custom);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::Combo(
			/*Edge*/"Edge",
			&cvar.aa_edge,
			/*Off\0Standing\00In move\0All\0All & fake\0*/"Off\x00Standing\x00""0In move\x00""All\x00""All & fake\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Pitch*/"Pitch",
			&cvar.aa_pitch,
			/*Off\0Down\0Up\0Fake down\0Fake up\0Fake jitter\0Random\0*/"Off\x00""Down\x00Up\x00""Fake down\x00""Fake up\x00""Fake jitter\x00Random\x00");

		Sakura::Menu::Widgets::Combo(
			/*Yaw*/"Yaw",
			&cvar.aa_yaw, 
			/*Off\0180\0180 jitter\0Slow spin\0Fast spin\0Jitter\0Sideways\0Random\0Static\0*/"Off\x00""180\x00""180 jitter\x00Slow spin\x00""Fast spin\x00Jitter\x00Sideways\x00Random\x00Static\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Yaw While Running*/"Yaw While Running",
			&cvar.aa_yaw_while_running,
			/*Off\0180\0180 jitter\0Slow spin\0Fast spin\0Jitter\0Sideways\0Random\0Static\0*/"Off\x00""180\x00""180 jitter\x00Slow spin\x00""Fast spin\x00Jitter\x00Sideways\x00Random\x00Static\x00");

		Sakura::Menu::Widgets::Combo(
			"Roll mode",
			&cvar.aa_roll,
			/*Off\0180\0180 jitter\0Slow spin\0Fast spin\0Jitter\0Sideways\0Random\0Static\0*/"Off\x00""180\x00""180 jitter\x00Slow spin\x00""Fast spin\x00Jitter\x00Sideways\x00Random\x00Static\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Roll While Running*/"Roll While Running",
			&cvar.aa_roll_while_running, 
			/*Off\0180\0180 jitter\0Slow spin\0Fast spin\0Jitter\0Sideways\0Random\0Static\0*/"Off\x00""180\x00""180 jitter\x00Slow spin\x00""Fast spin\x00Jitter\x00Sideways\x00Random\x00Static\x00");
		Sakura::Menu::Widgets::SliderFloat(/*Static Roll*/"Static Roll", &cvar.aa_roll_static, -180.f, 180.f, u8"%.0f�");
		Sakura::Menu::Widgets::SliderFloat(/*Static Yaw*/"Static Yaw", &cvar.aa_yaw_static, -180.f, 180.f, u8"%.0f�");

		Sakura::Menu::Widgets::SliderFloat(/*Yaw Jitter Angle*/"Yaw Jitter Angle", &cvar.aa_yaw_jitter_angle, -180.f, 180.f, u8"%.0f�");
		Sakura::Menu::Widgets::SliderFloat(/*Yaw Jitter Variance*/"Yaw Jitter Variance", &cvar.aa_yaw_jitter_much, 1.f, 90.f, u8"%.0f�");

		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Rage::FakeLag()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.fakelag_active);
		Sakura::Menu::Widgets::Checkbox(/*Fakelag While Shooting*/"Fakelag While Shooting", &cvar.fakelag_while_shooting);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Fakelag Limit*/"Fakelag Limit", &cvar.fakelag_limit, 0.f, 30.f, "%.0f");
		
		Sakura::Menu::Widgets::SliderFloat(/*Fakelag Variance*/"Fakelag Variance", &cvar.fakelag_variance, 0.f, 100.f, "%.0f");
		
		Sakura::Menu::Widgets::Combo(
			/*Fakelag Move*/"Fakelag Move",
			&cvar.fakelag_move,
			/*On land\0On move\0In air\0All\0*/"On land\x00On move\x00In air\x00""All\x00");
		
		Sakura::Menu::Widgets::Combo(
			/*Fakelag Type*/"Fakelag Type",
			&cvar.fakelag_type,
			/*Dynamic\0Maximum\0Flucture\0Break lag compensation\0*/"Dynamic\x00Maximum\x00""Flucture\x00""Break lag compensation\x00");
		ImGui::PopItemWidth();
	}
}

void Sakura::Menu::Tabs::Rage::Speedhack()
{
	{
		Sakura::Menu::Widgets::Checkbox(/*Enable*/"Enable", &cvar.speedhack_active);
		Sakura::Menu::Widgets::Checkbox(/*Auto Direction*/"Auto Direction", &cvar.route_direction);
		Sakura::Menu::Widgets::Checkbox(/*Auto Jump*/"Auto Jump", &cvar.route_jump);
	}
	{
		ImGui::PushItemWidth(-1);
		Sakura::Menu::Widgets::SliderFloat(/*Speed*/"Speed", &cvar.speedhack_speed, 2.f, 64.f, "%.0f");
		ImGui::PopItemWidth();
	}
}
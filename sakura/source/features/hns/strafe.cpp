#include "../../client.h"

bool Sakura::HNS::Strafe::Packet = false;
bool Sakura::HNS::Strafe::Active = false;

float FrameCount;
float FpsCount;
float InterpFps;
float PreStrafe;
float JumpOff;

float Keyforwardm = false;
float Keymoveleft = false;
float Keymoveright = false;
float Keyback = false;
float Keyduck = false;
float Keyjump = false;

bool Cstrafe = false;

Vector vStart, vEnd;
Vector vStartjumppos;
float flJumpdist;
float flJumpmesstime;
bool bJumped;

float YawForVec(float* fwd)
{
	if (fwd[1] == 0 && fwd[0] == 0)
		return 0;
	else
	{
		float yaw = static_cast<float>(atan2(fwd[1], fwd[0]) * (180 / M_PI));
		if (yaw < 0)yaw += 360;
		return yaw;
	}
}

inline float EndSpeed(float StartSpeed, float gravity, float frametime, float distance)
{
	while (distance > 0)
	{
		StartSpeed += gravity * frametime;
		float dist = StartSpeed * frametime;
		distance -= dist;
	}
	return StartSpeed;
}

inline float interp(float s1, float s2, float s3, float f1, float f3)
{
	if (s2 == s1)return f1;
	if (s2 == s3)return f3;
	if (s3 == s1)return f1;
	return f1 + ((s2 - s1) / (s3 - s1)) * ((f3 - f1)/*/1*/);
}

float Damage()
{
	Vector start = pmove->origin;
	Vector vForward, vecEnd;
	float va[3];
	g_Engine.GetViewAngles(va);
	g_Engine.pfnAngleVectors(va, vForward, NULL, NULL);
	vecEnd[0] = start[0] + vForward[0] * 8192; vecEnd[1] = start[1] + vForward[1] * 8192; vecEnd[2] = start[2] + vForward[2] * 8192;
	pmtrace_t* trace = g_Engine.PM_TraceLine(start, vecEnd, 1, 2, -1);
	float fDistance = ((start.z) - (trace->endpos.z)) - (pmove->flags & FL_DUCKING) ? 18.0f : 36.0f;
	float endSpeed = EndSpeed(pmove->flFallVelocity, 800, 1 / 1000.0f, fDistance);
	if (interp(504.80001f, endSpeed, 1000, 1, 100) > 0)
		return interp(504.80001f, endSpeed, 1000, 1, 100);
	else return 0;
}

float Damage2()
{
	float endSpeed = EndSpeed(pmove->flFallVelocity, 800, 1 / 1000.0f, g_Local.flHeightorigin);
	if (interp(504.80001f, endSpeed, 1000, 1, 100) > 0)
		return interp(504.80001f, endSpeed, 1000, 1, 100);
	else return 0;
}

void TraceEdge(int x,int y, float& mind)
{
	Vector start = pmove->origin;
	start[2] -= 0.1f;
	Vector end = start;
	end[1] += x * mind;
	end[0] += y * mind;
	pmtrace_s* t1 = g_Engine.PM_TraceLine(end, start, 1, (pmove->flags & FL_DUCKING) ? 1 : 0, -1);
	if (!(t1->startsolid))
		mind = (t1->endpos - start).Length2D();
}

inline float EdgeDistance() 
{
	float mind = 250;
	TraceEdge(-1, 0, mind);
	TraceEdge(1, 0, mind);
	TraceEdge(0, 1, mind);
	TraceEdge(0, -1, mind);
	TraceEdge(-1, -1, mind);
	TraceEdge(1, 1, mind);
	TraceEdge(1, -1, mind);
	TraceEdge(-1, 1, mind);
	return mind;
}

void Kz(float, struct usercmd_s *cmd)
{
	if (bJumped && (pmove->flags & FL_ONGROUND || pmove->movetype == MOVETYPE_FLY))
	{
		Vector endpos = pmove->origin;

		endpos.z -= (pmove->flags & FL_DUCKING) ? 18.0f : 36.0f;
		vEnd = endpos;

		if (endpos.z == vStartjumppos.z)
		{
			Vector lj = endpos - vStartjumppos;
			float dist = lj.Length() + 32.0625f + 0.003613f;

			if (dist >= 200)
			{
				InterpFps = FpsCount / FrameCount;
				FpsCount = 0;
				FrameCount = 0;
				flJumpdist = dist;
				flJumpmesstime = static_cast<float>(GetTickCount() + (int)cvar.kz_display_time * 1000);
			}
		}

		bJumped = false;
	}

	if (!bJumped && (pmove->flags & FL_ONGROUND) && cmd->buttons & IN_JUMP)
	{
		PreStrafe = pmove->velocity.Length2D();

		if (EdgeDistance() != 250)
			JumpOff = EdgeDistance();
		else 
			JumpOff = 0;

		vStartjumppos = pmove->origin;
		vStartjumppos.z -= (pmove->flags & FL_DUCKING) ? 18.0f : 36.0f;
		vStart = vStartjumppos;
		bJumped = true;
	}

	if (cmd->buttons & IN_FORWARD) 
		Keyforwardm = true;
	else 
		Keyforwardm = false;

	if (cmd->buttons & IN_MOVELEFT) 
		Keymoveleft = true;
	else 
		Keymoveleft = false;

	if (cmd->buttons & IN_MOVERIGHT) 
		Keymoveright = true;
	else 
		Keymoveright = false;

	if (cmd->buttons & IN_BACK) 
		Keyback = true;
	else 
		Keyback = false;

	if (cmd->buttons & IN_DUCK) 
		Keyduck = true;
	else 
		Keyduck = false;

	if (cmd->buttons & IN_JUMP) 
		Keyjump = true;
	else 
		Keyjump = false;
}


void Sakura::HNS::Strafe::Logic(usercmd_s* cmd)
{
	if (!cvar.kz_strafe)
		return;

	if (!Active)
		return;

	if (!(pmove->flags & FL_ONGROUND) && (pmove->movetype != MOVETYPE_FLY) && !(cmd->buttons & IN_ATTACK) && !(cmd->buttons & IN_ATTACK2 && IsCurWeaponKnife()))
	{
		if (cvar.kz_strafe_psilent ? !Packet : 1)
		{
			if (cvar.kz_strafe_psilent)
				bSendpacket(false);

			if (pmove->velocity.Length2D() < 15)
				cmd->forwardmove = 400, cmd->sidemove = 0;
			else
			{
				float dir = 0;
				if (cmd->buttons & IN_MOVERIGHT)
					dir = 90;
				if (cmd->buttons & IN_BACK)
					dir = 180;
				if (cmd->buttons & IN_MOVELEFT)
					dir = -90;

				Vector ViewAngles;

				g_Engine.GetViewAngles(ViewAngles);
				ViewAngles.y += dir;

				Vector vspeed = Vector(pmove->velocity.x / pmove->velocity.Length(), pmove->velocity.y / pmove->velocity.Length(), 0.0f);
				float va_speed = YawForVec(vspeed);
				float adif = va_speed - ViewAngles.y;

				while (adif < -180)
					adif += 360;

				while (adif > 180)
					adif -= 360;

				cmd->sidemove = (437.8928f) * (adif > 0 ? 1 : -1);
				cmd->forwardmove = 0;
				cmd->viewangles.y -= (-adif);

				float sdmw = cmd->sidemove;
				float fdmw = cmd->forwardmove;

				if (cmd->buttons & IN_MOVERIGHT)
					cmd->forwardmove = -sdmw, cmd->sidemove = fdmw;

				if (cmd->buttons & IN_BACK)
					cmd->forwardmove = -fdmw, cmd->sidemove = -sdmw;

				if (cmd->buttons & IN_MOVELEFT)
					cmd->forwardmove = sdmw, cmd->sidemove = -fdmw;
			}
		}

		if (cvar.kz_strafe_psilent)
			Packet = !Packet;
	}
	else
		Packet = false;
}

void KzFameCount()
{
	if (bJumped)
	{
		FrameCount += 1;
		FpsCount += (1 / pmove->frametime);
	}
}

void DrawKzWindows()
{
	if (!cvar.kz_show_kz)
		return;

	if (!Sakura::Player::Local::IsAlive())
		return;

	ImVec2 windowpos;
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.25f));
	ImGui::SetNextWindowPos(ImVec2(20, (ImGui::GetIO().DisplaySize.y / 2) - ImGui::GetIO().DisplaySize.y / 20 * 1), ImGuiCond_Once);
	ImGui::Begin(/*kz*/"kz", NULL, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize);
	{
		ImVec4 col_default_text = ImGui::GetStyleColorVec4(ImGuiCol_Text);
		ImVec4 col = col_default_text;
		ImVec4 col2 = col_default_text;
		static float fMaxPspeed = 0.f;
		if (pmove->velocity.Length2D() == 0)
			fMaxPspeed = 0.0;
		if (pmove->velocity.Length2D() > fMaxPspeed)
			fMaxPspeed = pmove->velocity.Length2D();
		if (Damage() >= g_Local.iPostHealth)
			col = ImColor(1.f, 0.f, 0.f, 1.0f);
		if (Damage2() >= g_Local.iPostHealth)
			col2 = ImColor(1.f, 0.f, 0.f, 1.0f);

		if (flJumpmesstime > GetTickCount())
		{
			ImGui::Text(/*Display Time:   %.1f*/"Display Time:   %.1f", (flJumpmesstime - GetTickCount()) / 1000);
			ImGui::TextColored(ImVec4(1.f, 0.f, 1.f, 1.f), /*Fps:            %.1f*/"Fps:            %.1f", InterpFps);
			ImGui::TextColored(ImVec4(1.f, 0.f, 1.f, 1.f), /*Jump Off Edge:  %.1f*/"Jump Off Edge:  %.1f", JumpOff);
			ImGui::TextColored(ImVec4(1.f, 0.f, 1.f, 1.f), /*Jump Distance:  %.1f*/"Jump Distance:  %.1f", flJumpdist);
			ImGui::TextColored(ImVec4(1.f, 0.f, 1.f, 1.f), /*Start speed:    %.1f*/"Start speed:    %.1f", PreStrafe);
		}
		ImGui::TextColored(col, /*Damage Predict: %.1f*/"Damage Predict: %.1f", Damage());
		ImGui::TextColored(col2, /*Damage In Fall: %.1f*/"Damage In Fall: %.1f", Damage2());
		ImGui::Text(/*Height:         %.1f*/"Height:         %.1f", g_Local.flHeightorigin);
		ImGui::Text(/*Ground Angle:   %.1f*/"Ground Angle:   %.1f", g_Local.flGroundangle);
		ImGui::Text(/*Speed:          %.1f*/"Speed:          %.1f", pmove->velocity.Length2D());
		ImGui::Text(/*Speed Max:      %.1f*/"Speed Max:      %.1f", fMaxPspeed);
		ImGui::Text(/*Speed In Fall:  %.1f*/"Speed In Fall:  %.1f", pmove->flFallVelocity);
		ImGui::TextColored(ImVec4(1.f, 0.f, EdgeDistance(), 1.f), /*Edge Distance:  %.1f*/"Edge Distance:  %.1f", EdgeDistance());

		windowpos.x = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x + 5;
		windowpos.y = ImGui::GetWindowPos().y;
	}
	ImGui::PopStyleColor();
	ImGui::End();

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.25f));
	ImGui::SetNextWindowPos(ImVec2(windowpos.x, windowpos.y), ImGuiCond_Always);
	if (ImGui::Begin(/*kzkeys*/"kzkeys", NULL, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::Text("%s", Keyforwardm ? /*  W*/"  W" : " |");
		ImGui::Text("%s %s %s", Keymoveleft ? /*A*/"A" : /*-*/"-", Keyback ? /*S*/"S" : /*+*/"+", Keymoveright ? /*D*/"D" : /*-*/"-");
		ImGui::Text(Keyduck ? /* Duck*/" Duck" : " |");
		ImGui::Text(Keyjump ? /* Jump*/" Jump" : " |");
	}
	ImGui::PopStyleColor();
	ImGui::End();
}
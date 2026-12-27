#include "../../../client.h"

int Sakura::Hitboxes::HeadBox[33];
int Sakura::Hitboxes::HitboxBone[33];

std::vector<playermodelfiles_t> PlayerModelFiles;

std::vector<worldbone_t> WorldBone;
std::vector<worldhitbox_t> WorldHitbox;

std::vector<playerbone_t> PlayerBone;
std::vector<playerhitbox_t> PlayerHitbox;
std::vector<playerhitboxnum_t> PlayerHitboxNum;

void Sakura::Hitboxes::TransformVector(Vector in1, float in2[3][4], float* out)
{
	out[0] = DotProduct(in1, in2[0]) + in2[0][3];
	out[1] = DotProduct(in1, in2[1]) + in2[1][3];
	out[2] = DotProduct(in1, in2[2]) + in2[2][3];
}

bool Sakura::Hitboxes::IsShield(const Vector* origin)
{
	int from[12] = { 7, 23, 7, 44, 23, 7, 23, 44, 44, 44, 7, 23 };
	int to[12] = { 8, 27, 8, 52, 27, 8, 27, 52, 52, 52, 8, 27 };

	for (size_t x = 0; x < 12; ++x)
	{
		float fDistance = ((origin[SkeletonHitboxMatrix[x][0]]) - (origin[SkeletonHitboxMatrix[x][1]])).Length();
		int distance = static_cast<int>(round(fDistance));
		if (distance < from[x] || distance > to[x]) return false;
	}

	return true;
}

bool Sakura::Hitboxes::IsValidModelIndex(const int modelType, const int team)
{
	switch (static_cast<ModelType_e>(modelType))
	{
	case CS_GIGN:
	case CS_GSG9:
	case CS_SAS:
	case CS_URBAN:
	case CS_SPETSNAZ:
		return team == TEAM_CT;
	case CS_LEET:
	case CS_GUERILLA:
	case CS_ARCTIC:
	case CS_TERROR:
	case CS_MILITIA:
		return team == TEAM_TT;
	default:
		break;
	}

	return false;
}

void Sakura::Hitboxes::GetWorldHitboxes(cl_entity_s* ent)
{
	if (!ent || !ent->model || !ent->model->name)
		return;

	const char* modelName = ent->model->name;
	const bool isViewModel = ent == g_Local.ViewModel;
	const bool isWorldWeapon = !isViewModel
		&& !strstr(modelName, "w_grenade1.mdl")
		&& !strstr(modelName, "molotov_fire_floor.mdl")
		&& strstr(modelName, "w_") != nullptr;

	const bool wantWorldBones = isWorldWeapon && cvar.skeleton_world_bone != 0;
	const bool wantWorldHitboxes = isWorldWeapon && cvar.skeleton_world_hitbox != 0;
	const bool wantWorldEsp = isWorldWeapon && (cvar.visual_box_world || cvar.visual_name_world || cvar.visual_model_world);
	const bool wantViewModelHitbox = isViewModel && cvar.skeleton_view_model_hitbox && Sakura::ScreenShot::IsVisuals();

	if (!wantWorldBones && !wantWorldHitboxes && !wantWorldEsp && !wantViewModelHitbox)
		return;

	studiohdr_t* pStudioHeader = (studiohdr_t*)g_Studio.Mod_Extradata(ent->model);
	if (!pStudioHeader)
		return;

	mstudiobbox_t* pHitbox = (mstudiobbox_t*)((byte*)pStudioHeader + pStudioHeader->hitboxindex);
	if (!pHitbox)
		return;

	mstudiobone_t* pbones = (mstudiobone_t*)((byte*)pStudioHeader + pStudioHeader->boneindex);
	if (!pbones)
		return;

	BoneMatrix_t* pBoneMatrix = (BoneMatrix_t*)g_Studio.StudioGetBoneTransform();
	if (!pBoneMatrix)
		return;

	if (wantWorldBones)
	{
		for (int i = 0; i < pStudioHeader->numbones; ++i)
		{
			worldbone_t Bones;

			Bones.vBone[0] = (*pBoneMatrix)[i][0][3];
			Bones.vBone[1] = (*pBoneMatrix)[i][1][3];
			Bones.vBone[2] = (*pBoneMatrix)[i][2][3];
			Bones.vBoneParent[0] = (*pBoneMatrix)[pbones[i].parent][0][3];
			Bones.vBoneParent[1] = (*pBoneMatrix)[pbones[i].parent][1][3];
			Bones.vBoneParent[2] = (*pBoneMatrix)[pbones[i].parent][2][3];
			Bones.parent = pbones[i].parent;

			WorldBone.push_back(Bones);
		}
	}

	if (wantWorldHitboxes || wantWorldEsp)
	{
		worldesp_t Esp;

		if (wantWorldEsp)
		{
			Esp.index = ent->curstate.owner;

			if (pStudioHeader->numbones)
			{
				Esp.origin[0] = (*pBoneMatrix)[0][0][3];
				Esp.origin[1] = (*pBoneMatrix)[0][1][3];
				Esp.origin[2] = (*pBoneMatrix)[0][2][3];
			}
			else
				Esp.origin = ent->origin;

			Sakura::Strings::getfilename(modelName, Esp.name, sizeof(Esp.name));
			Esp.WorldEspHitbox.reserve(pStudioHeader->numhitboxes);
		}

		for (int i = 0; i < pStudioHeader->numhitboxes; ++i)
		{
			Vector vCubePointsTrans[8], vCubePoints[8];

			vCubePoints[0] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
			vCubePoints[1] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
			vCubePoints[2] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
			vCubePoints[3] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
			vCubePoints[4] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
			vCubePoints[5] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
			vCubePoints[6] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);
			vCubePoints[7] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);

			for (size_t x = 0; x < 8; ++x)
				TransformVector(vCubePoints[x], (*pBoneMatrix)[pHitbox[i].bone], vCubePointsTrans[x]);

			if (wantWorldHitboxes)
			{
				worldhitbox_t Hitboxes;

				for (size_t x = 0; x < 8; ++x)
					Hitboxes.vCubePointsTrans[x] = vCubePointsTrans[x];

				WorldHitbox.push_back(Hitboxes);
			}

			if (wantWorldEsp)
			{
				esphitbox_t EspHitbox;

				for (size_t x = 0; x < 8; ++x)
					EspHitbox.HitboxMulti[x] = vCubePointsTrans[x];

				Esp.WorldEspHitbox.push_back(EspHitbox);
			}
		}

		if (wantWorldEsp)
			WorldEsp.push_back(std::move(Esp));
	}

	if (ent == g_Local.ViewModel)
	{
		bool Visuals = Sakura::ScreenShot::IsVisuals();

		if (cvar.skeleton_view_model_hitbox && Visuals)
		{
			glDisable(GL_TEXTURE_2D);
			glEnable(GL_BLEND);
			glEnable(GL_LINE_SMOOTH);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

			ImRGBA viewModelHitboxColor = Sakura::Colors::GetCustomizedColor(cvar.skeleton_view_model_hitbox_color, cvar.rainbow_viewmodel_hitbox);

			for (int i = 0; i < pStudioHeader->numhitboxes; ++i)
			{
				Vector vCubePointsTrans[8], vCubePoints[8];

				vCubePoints[0] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
				vCubePoints[1] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
				vCubePoints[2] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
				vCubePoints[3] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
				vCubePoints[4] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
				vCubePoints[5] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
				vCubePoints[6] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);
				vCubePoints[7] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);

				for (size_t x = 0; x < 8; ++x)
					TransformVector(vCubePoints[x], (*pBoneMatrix)[pHitbox[i].bone], vCubePointsTrans[x]);

				glLineWidth(1);
				glColor4f(viewModelHitboxColor.r, viewModelHitboxColor.g, viewModelHitboxColor.b, viewModelHitboxColor.a);

				for (size_t x = 0; x < 12; ++x)
				{
					glBegin(GL_LINES);
					glVertex3fv(vCubePointsTrans[SkeletonHitboxMatrix[x][0]]);
					glVertex3fv(vCubePointsTrans[SkeletonHitboxMatrix[x][1]]);
					glEnd();
				}

				glPointSize(3);
				glColor4f(viewModelHitboxColor.r, viewModelHitboxColor.g, viewModelHitboxColor.b, viewModelHitboxColor.a - 0.3f);
				glBegin(GL_POINTS);

				for (size_t x = 0; x < 8; ++x)
					glVertex3fv(vCubePointsTrans[x]);

				glEnd();
			}
			glEnable(GL_TEXTURE_2D);
			glDisable(GL_BLEND);
			glDisable(GL_LINE_SMOOTH);
		}
	}
}

void Sakura::Hitboxes::GetPlayerHitboxes(const cl_entity_s* ent)
{
	if (!ent)
		return;

	if (!ent->player)
		return;

	const int playerIndex = ent->index;

	if (ent == &g_Player[playerIndex].playerHistory ||
		ent == &g_Player[playerIndex].playerDeathMark[0] ||
		ent == &g_Player[playerIndex].playerDeathMark[1])
		return;

	if (playerIndex > 0 && playerIndex <= g_Engine.GetMaxClients())
	{
		const bool wantBones = cvar.skeleton_player_bone != 0;
		const bool wantSkeletonHitbox = cvar.skeleton_player_hitbox != 0;
		const bool wantHitboxNumbers = cvar.visual_model_hitbox != 0;
		const bool wantEsp = cvar.visual_box || cvar.visual_health || cvar.visual_name || cvar.visual_model || cvar.visual_weapon || cvar.visual_vip || cvar.visual_reload_bar;
		const bool wantAim = cvar.rage_active || cvar.knifebot_active || cvar.legit[g_Local.weapon.m_iWeaponID].active || cvar.legit[g_Local.weapon.m_iWeaponID].trigger_active || cvar.rage_antiaim_active || cvar.visual_bullet_trace || cvar.visual_bullet_trace_local || cvar.notifications_missed_shot_spread != 0.0f || cvar.visual_hitmarker != 0.0f || cvar.visual_hitmarker_damage != 0.0f;
		const bool wantEyeUpdate = cvar.visual_bullet_trace || cvar.visual_line_of_sight || (cvar.visual_lines && cvar.visual_chase_cam);

		if (!wantBones && !wantSkeletonHitbox && !wantHitboxNumbers && !wantEsp && !wantAim && !wantEyeUpdate)
			return;

		static cvar_t* cl_minmodels = g_Engine.pfnGetCvarPointer("cl_minmodels");
		static cvar_t* cl_min_t = g_Engine.pfnGetCvarPointer("cl_min_t");
		static cvar_t* cl_min_ct = g_Engine.pfnGetCvarPointer("cl_min_ct");

		model_s* m_pRenderModel = nullptr;

		if (cl_minmodels && cl_minmodels->value)
		{
			if (g_Player[playerIndex].iTeam == TEAM_TT)
			{
				int modelindex = (cl_min_t && IsValidModelIndex(static_cast<int>(cl_min_t->value), TEAM_TT)) ? static_cast<int>(cl_min_t->value) : CS_LEET;
				m_pRenderModel = g_Studio.Mod_ForName(PlayerModelFiles[modelindex].name, false);
			}
			else if (g_Player[playerIndex].iTeam == TEAM_CT)
			{
				if (g_Player[playerIndex].bVip)
				{
					m_pRenderModel = g_Studio.Mod_ForName(PlayerModelFiles[CS_VIP].name, false);
				}
				else
				{
					int modelindex = (cl_min_ct && IsValidModelIndex(static_cast<int>(cl_min_ct->value), TEAM_CT)) ? static_cast<int>(cl_min_ct->value) : CS_GIGN;
					m_pRenderModel = g_Studio.Mod_ForName(PlayerModelFiles[modelindex].name, false);
				}
			}
		}
		else
			m_pRenderModel = g_Studio.SetupPlayerModel(playerIndex - 1);

		if (!m_pRenderModel)
			return;

		studiohdr_t* pStudioHeader = (studiohdr_t*)g_Studio.Mod_Extradata(m_pRenderModel);
		if (!pStudioHeader)
			return;

		mstudiobbox_t* pHitbox = (mstudiobbox_t*)((byte*)pStudioHeader + pStudioHeader->hitboxindex);
		if (!pHitbox)
			return;

		mstudiobone_t* pbones = (mstudiobone_t*)((byte*)pStudioHeader + pStudioHeader->boneindex);
		if (!pbones)
			return;

		BoneMatrix_t* pBoneMatrix = (BoneMatrix_t*)g_Studio.StudioGetBoneTransform();
		if (!pBoneMatrix)
			return;
		if (wantBones)
		{
			for (int i = 0; i < pStudioHeader->numbones; ++i)
			{
				if (pbones[i].parent >= 0)
				{
					playerbone_t Bones;

					Bones.vBone[0] = (*pBoneMatrix)[i][0][3];
					Bones.vBone[1] = (*pBoneMatrix)[i][1][3];
					Bones.vBone[2] = (*pBoneMatrix)[i][2][3];
					Bones.vBoneParent[0] = (*pBoneMatrix)[pbones[i].parent][0][3];
					Bones.vBoneParent[1] = (*pBoneMatrix)[pbones[i].parent][1][3];
					Bones.vBoneParent[2] = (*pBoneMatrix)[pbones[i].parent][2][3];
					Bones.index = playerIndex;

					PlayerBone.push_back(Bones);
				}
			}
		}

		playeresp_t Esp;

		if (wantEsp)
		{
			Esp.index = playerIndex;

			if (pStudioHeader->numbones)
			{
				Esp.origin[0] = (*pBoneMatrix)[0][0][3];
				Esp.origin[1] = (*pBoneMatrix)[0][1][3];
				Esp.origin[2] = (*pBoneMatrix)[0][2][3];
			}
			else
				Esp.origin = ent->origin;

			Esp.sequence = ent->curstate.sequence;
			Esp.weaponmodel = ent->curstate.weaponmodel;
			Sakura::Strings::getfilename(m_pRenderModel->name, Esp.model, sizeof(Esp.model));
			Esp.PlayerEspHitbox.reserve(pStudioHeader->numhitboxes);
		}

		playeraim_t Aim;

		if (wantAim)
		{
			Aim.index = playerIndex;
			Aim.origin = ent->origin;
			Aim.sequence = ent->curstate.sequence;
			strncpy_s(Aim.modelname, sizeof(Aim.modelname), m_pRenderModel->name, _TRUNCATE);
			Aim.PlayerAimHitbox.reserve(pStudioHeader->numhitboxes);
		}

		const bool needHitboxGeometry = wantHitboxNumbers || wantSkeletonHitbox || wantEsp || wantAim;
		const Vector vEye = pmove->origin + pmove->view_ofs;
		int numhitboxes = 0;

		for (int i = 0; i < pStudioHeader->numhitboxes; ++i)
		{
			Vector vBBMax, vBBMin;
			TransformVector(pHitbox[i].bbmin, (*pBoneMatrix)[pHitbox[i].bone], vBBMin);
			TransformVector(pHitbox[i].bbmax, (*pBoneMatrix)[pHitbox[i].bone], vBBMax);

			if (i == 11)
				g_Player[playerIndex].vEye = (vBBMax + vBBMin) * 0.5f + (ent->curstate.origin - ent->prevstate.origin) * (ent->curstate.animtime - ent->prevstate.animtime);

			if (!needHitboxGeometry)
				continue;

			Vector vCubePointsTrans[8], vCubePoints[8];

			vCubePoints[0] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
			vCubePoints[1] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
			vCubePoints[2] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmin.z);
			vCubePoints[3] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmin.z);
			vCubePoints[4] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
			vCubePoints[5] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmax.y, pHitbox[i].bbmax.z);
			vCubePoints[6] = Vector(pHitbox[i].bbmin.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);
			vCubePoints[7] = Vector(pHitbox[i].bbmax.x, pHitbox[i].bbmin.y, pHitbox[i].bbmax.z);

			for (size_t x = 0; x < 8; ++x)
				TransformVector(vCubePoints[x], (*pBoneMatrix)[pHitbox[i].bone], vCubePointsTrans[x]);

			if (!IsShield(vCubePointsTrans))
			{
				if (wantHitboxNumbers)
				{
					playerhitboxnum_t HitboxesNum;

					HitboxesNum.HitboxPos = (vBBMax + vBBMin) * 0.5f;
					HitboxesNum.Hitbox = i;

					PlayerHitboxNum.push_back(HitboxesNum);
				}

				if (wantSkeletonHitbox)
				{
					playerhitbox_t Hitboxes;

					Hitboxes.index = playerIndex;

					for (size_t x = 0; x < 8; ++x)
						Hitboxes.vCubePointsTrans[x] = vCubePointsTrans[x];

					PlayerHitbox.push_back(Hitboxes);
				}

				if (wantEsp)
				{
					esphitbox_t EspHitbox;

					for (size_t x = 0; x < 8; ++x)
						EspHitbox.HitboxMulti[x] = vCubePointsTrans[x];

					Esp.PlayerEspHitbox.push_back(EspHitbox);
				}

				if (wantAim)
				{
					playeraimhitbox_t AimHitbox;

					for (size_t x = 0; x < 8; ++x)
					{
						AimHitbox.HitboxMulti[x] = vCubePointsTrans[x];
						AimHitbox.HitboxPointsFOV[x] = g_Local.vPrevForward.AngleBetween(AimHitbox.HitboxMulti[x] - vEye);
					}

					AimHitbox.Hitbox = (vBBMax + vBBMin) * 0.5f;
					AimHitbox.HitboxFOV = g_Local.vPrevForward.AngleBetween(AimHitbox.Hitbox - vEye);
					AimHitbox.index = i;
					AimHitbox.group = pHitbox[i].group;
					Aim.PlayerAimHitbox.push_back(AimHitbox);
				}

				numhitboxes++;
			}
		}
		if (wantEsp)
			PlayerEsp.push_back(std::move(Esp));
		if (wantAim)
			PlayerAim.push_back(std::move(Aim));
	}
}

void Sakura::Hitboxes::Get()
{
	cl_entity_s* ent = g_Studio.GetCurrentEntity();

	GetWorldHitboxes(ent);
	GetPlayerHitboxes(ent);
	Snaplines::Draw(ent);
}

void Sakura::Hitboxes::InitPlayerModels()
{
	playermodelfiles_t file;

	sprintf(file.name, /*models/player.mdl*/"models/player.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/leet/leet.mdl*/"models/player/leet/leet.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/gign/gign.mdl*/"models/player/gign/gign.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/vip/vip.mdl*/"models/player/vip/vip.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/gsg9/gsg9.mdl*/"models/player/gsg9/gsg9.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/guerilla/guerilla.mdl*/"models/player/guerilla/guerilla.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/arctic/arctic.mdl*/"models/player/arctic/arctic.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/sas/sas.mdl*/"models/player/sas/sas.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/terror/terror.mdl*/"models/player/terror/terror.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/urban/urban.mdl*/"models/player/urban/urban.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/spetsnaz/spetsnaz.mdl*/"models/player/spetsnaz/spetsnaz.mdl");
	PlayerModelFiles.push_back(file);

	sprintf(file.name, /*models/player/militia/militia.mdl*/"models/player/militia/militia.mdl");
	PlayerModelFiles.push_back(file);
}

void Sakura::Esp::Player::DrawSkeleton()
{
	if (!Sakura::ScreenShot::IsVisuals())
		return;

	for (const playerbone_t& Bones : PlayerBone)
	{
		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[Bones.index] == IDHOOK_PLAYER_OFF)
			continue;

		if (!cvar.visual_visual_team && g_Player[Bones.index].iTeam == g_Local.iTeam)
			continue;

		if (!Sakura::Player::IsAlive(Bones.index))
			continue;

		ImRGBA skeletonColor = Sakura::Colors::GetCustomizedTeamColor(Bones.index, cvar.skeleton_player_bone_color_tt, cvar.skeleton_player_bone_color_ct,
			cvar.rainbow_skeleton_tt, cvar.rainbow_skeleton_ct);

		float CalcAnglesMin[2], CalcAnglesMax[2];
		if (WorldToScreen(Bones.vBone, CalcAnglesMin) && WorldToScreen(Bones.vBoneParent, CalcAnglesMax))
			ImGui::GetCurrentWindow()->DrawList->AddLine({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, { IM_ROUND(CalcAnglesMax[0]), IM_ROUND(CalcAnglesMax[1]) }, ImColor(skeletonColor.r, skeletonColor.g, skeletonColor.b, skeletonColor.a));
	}

	for (const playerhitbox_t& Hitbox : PlayerHitbox)
	{
		if (cvar.visual_idhook_only && IdHook::FirstKillPlayer[Hitbox.index] == IDHOOK_PLAYER_OFF)
			continue;

		if (!cvar.visual_visual_team && g_Player[Hitbox.index].iTeam == g_Local.iTeam)
			continue;

		if (!Sakura::Player::IsAlive(Hitbox.index))
			continue;

		ImRGBA hitboxColor = Sakura::Colors::GetCustomizedTeamColor(Hitbox.index, cvar.skeleton_player_hitbox_color_tt, cvar.skeleton_player_hitbox_color_ct);

		for (size_t x = 0; x < 12; ++x)
		{
			float CalcAnglesMin[2], CalcAnglesMax[2];
			if (WorldToScreen(Hitbox.vCubePointsTrans[SkeletonHitboxMatrix[x][0]], CalcAnglesMin) && WorldToScreen(Hitbox.vCubePointsTrans[SkeletonHitboxMatrix[x][1]], CalcAnglesMax))
				ImGui::GetCurrentWindow()->DrawList->AddLine({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, { IM_ROUND(CalcAnglesMax[0]), IM_ROUND(CalcAnglesMax[1]) }, ImColor(hitboxColor.r, hitboxColor.g, hitboxColor.b, hitboxColor.a));
		}
	}

	for (const playerhitboxnum_t& HitboxNum : PlayerHitboxNum)
	{
		float CalcAnglesMin[2];
		if (WorldToScreen(HitboxNum.HitboxPos, CalcAnglesMin))
		{
			char str[256];
			sprintf(str, "%d", HitboxNum.Hitbox);
			ImGui::GetCurrentWindow()->DrawList->AddText({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, Sakura::Colors::White(), str);
		}
	}
}

void Sakura::Esp::World::DrawSkeleton()
{
	const ImRGBA worldBoneColor = Sakura::Colors::GetCustomizedColor(cvar.skeleton_world_bone_color, cvar.rainbow_world_bone);
	const ImRGBA worldHitboxColor = Sakura::Colors::GetCustomizedColor(cvar.skeleton_world_hitbox_color, cvar.rainbow_world_hitbox);

	for (const worldbone_t& Bone : WorldBone)
	{
		if (Bone.parent >= 0)
		{
			float CalcAnglesMin[2], CalcAnglesMax[2];
			if (WorldToScreen(Bone.vBone, CalcAnglesMin) && WorldToScreen(Bone.vBoneParent, CalcAnglesMax))
				ImGui::GetCurrentWindow()->DrawList->AddLine({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, { IM_ROUND(CalcAnglesMax[0]), IM_ROUND(CalcAnglesMax[1]) }, ImColor(worldBoneColor.r, worldBoneColor.g, worldBoneColor.b, worldBoneColor.a));

			if (WorldToScreen(Bone.vBoneParent, CalcAnglesMin) && WorldBone[Bone.parent].parent != -1)
				ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ IM_ROUND(CalcAnglesMin[0]) - 1, IM_ROUND(CalcAnglesMin[1]) - 1 }, { IM_ROUND(CalcAnglesMin[0]) + 2, IM_ROUND(CalcAnglesMin[1]) + 2 }, ImColor(worldBoneColor.r, worldBoneColor.g, worldBoneColor.b, worldBoneColor.a - 0.7f));
			
			if (WorldToScreen(Bone.vBone, CalcAnglesMin))
				ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ IM_ROUND(CalcAnglesMin[0]) - 1, IM_ROUND(CalcAnglesMin[1]) - 1 }, { IM_ROUND(CalcAnglesMin[0]) + 2, IM_ROUND(CalcAnglesMin[1]) + 2 }, ImColor(worldBoneColor.r, worldBoneColor.g, worldBoneColor.b, worldBoneColor.a - 0.7f));
		}
		else
		{
			float CalcAnglesMin[2];
			if (WorldToScreen(Bone.vBone, CalcAnglesMin))
				ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ IM_ROUND(CalcAnglesMin[0]) - 1, IM_ROUND(CalcAnglesMin[1]) - 1 }, { IM_ROUND(CalcAnglesMin[0]) + 2, IM_ROUND(CalcAnglesMin[1]) + 2 }, ImColor(worldBoneColor.r, worldBoneColor.g, worldBoneColor.b, worldBoneColor.a));
		}
	}

	for (const worldhitbox_t& Hitbox : WorldHitbox)
	{
		for (size_t i = 0; i < 12; ++i)
		{
			float CalcAnglesMin[2], CalcAnglesMax[2];
			if (WorldToScreen(Hitbox.vCubePointsTrans[SkeletonHitboxMatrix[i][0]], CalcAnglesMin) && WorldToScreen(Hitbox.vCubePointsTrans[SkeletonHitboxMatrix[i][1]], CalcAnglesMax))
				ImGui::GetCurrentWindow()->DrawList->AddLine({ IM_ROUND(CalcAnglesMin[0]), IM_ROUND(CalcAnglesMin[1]) }, { IM_ROUND(CalcAnglesMax[0]), IM_ROUND(CalcAnglesMax[1]) }, ImColor(worldHitboxColor.r, worldHitboxColor.g, worldHitboxColor.b, worldHitboxColor.a));
		}

		for (size_t i = 0; i < 8; ++i)
		{
			float CalcAnglesMin[2];
			if (WorldToScreen(Hitbox.vCubePointsTrans[i], CalcAnglesMin))
				ImGui::GetCurrentWindow()->DrawList->AddRectFilled({ IM_ROUND(CalcAnglesMin[0]) - 1, IM_ROUND(CalcAnglesMin[1]) - 1 }, { IM_ROUND(CalcAnglesMin[0]) + 2, IM_ROUND(CalcAnglesMin[1]) + 2 }, ImColor(worldHitboxColor.r, worldHitboxColor.g, worldHitboxColor.b, worldHitboxColor.a - 0.7f));
		}
	}
}
#include "../../../../client.h"

std::deque<viewmodel_t> Sakura::Hands::ViewModel;
std::deque<viewmodeltexture_t> Sakura::Hands::ViewModelTexture;

void Sakura::Hands::Remove()
{
	if (!g_Local.ViewModel || !g_Local.ViewModel->model)
		return;

	studiohdr_t* pStudioHeader = (studiohdr_t*)g_Studio.Mod_Extradata(g_Local.ViewModel->model);

	if (!pStudioHeader)
		return;

	mstudiobodyparts_t* pBodyPart = (mstudiobodyparts_t*)((byte*)pStudioHeader + pStudioHeader->bodypartindex);

	if (!pBodyPart)
		return;

	if (cvar.visual_skins_viewmodel_nohands && Sakura::ScreenShot::IsVisuals())
	{
		for (int k = 0; k < pStudioHeader->numbodyparts; k++)
		{
			mstudiomodel_t* pSubModel = (mstudiomodel_t*)((byte*)pStudioHeader + pBodyPart[k].modelindex);
			for (int i = 0; i < pBodyPart[k].nummodels; i++)
			{
				short* pskinref = (short*)((byte*)pStudioHeader + pStudioHeader->skinindex);
				mstudiotexture_t* ptexture = (mstudiotexture_t*)((byte*)pStudioHeader + pStudioHeader->textureindex);
				mstudiomesh_t* pmesh = (mstudiomesh_t*)((byte*)pStudioHeader + pSubModel[i].meshindex);

				for (int j = pSubModel[i].nummesh - 1; j >= 0; j--)
				{
					for (const viewmodeltexture_t& Tex : ViewModelTexture)
					{
						if (!strcmp(ptexture[pskinref[pmesh[j].skinref]].name, Tex.name))
						{
							bool saved = false;
							for (const viewmodel_t& meshes : ViewModel)
							{
								if (!strcmp(meshes.name, ptexture[pskinref[pmesh[j].skinref]].name) &&
									meshes.meshindex == j && meshes.numbodyparts == k && meshes.nummodels == i &&
									!strcmp(meshes.modelname, g_Local.ViewModel->model->name))
								{
									saved = true;
									break;
								}

							}
							if (!saved)
							{
								viewmodel_t meshes;
								strcpy(meshes.name, ptexture[pskinref[pmesh[j].skinref]].name);
								meshes.meshindex = j;
								meshes.pmesh = pmesh[j];
								meshes.numbodyparts = k;
								meshes.nummodels = i;
								strcpy(meshes.modelname, g_Local.ViewModel->model->name);
								ViewModel.push_back(meshes);
							}

							//LogToFile("DISABLE %s", ptexture[pskinref[pmesh[j].skinref]].name);

							for (int x = j; x < pSubModel[i].nummesh - 1; x++)
							{
								//LogToFile("RECPLACING %s WITH %s", ptexture[pskinref[pmesh[x].skinref]].name, ptexture[pskinref[pmesh[x + 1].skinref]].name);
								pmesh[x] = pmesh[x + 1];
							}
							pSubModel[i].nummesh--;
						}
					}
				}
			}
		}
	}
	else
	{
		for (int i = ViewModel.size() - 1; i >= 0; i--)
		{
			if (!strcmp(ViewModel[i].modelname, g_Local.ViewModel->model->name))
			{
				mstudiomodel_t* pSubModel = (mstudiomodel_t*)((byte*)pStudioHeader + pBodyPart[ViewModel[i].numbodyparts].modelindex);
				mstudiomesh_t* pmesh = (mstudiomesh_t*)((byte*)pStudioHeader + pSubModel[ViewModel[i].nummodels].meshindex);

				pSubModel[ViewModel[i].nummodels].nummesh++;

				for (int x = pSubModel[ViewModel[i].nummodels].nummesh - 1; x > ViewModel[i].meshindex; x--)
				{
					//LogToFile("RESTORING %s WITH CURRENT %s", ptexture[pskinref[pmesh[x].skinref]].name, ptexture[pskinref[pmesh[x - 1].skinref]].name);
					pmesh[x] = pmesh[x - 1];
				}

				pmesh[ViewModel[i].meshindex] = ViewModel[i].pmesh;

				//LogToFile("ENABLE %s", ptexture[pskinref[pmesh[ViewModel[i].meshindex].skinref]].name);

				ViewModel.erase(ViewModel.begin() + i);
			}
		}
	}
}

void Sakura::Hands::InitTextures()
{
	viewmodeltexture_t Tex;

	sprintf(Tex.name, /*HAND_MALE_LONG.bmp*/"HAND_MALE_LONG.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*HAND_FEMALE_LONG.bmp*/"HAND_FEMALE_LONG.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*by_ramdezz_finger.bmp*/"by_ramdezz_finger.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*by_ramdezz_skin.BMP*/"by_ramdezz_skin.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*by_ramdezz_glove.bmp*/"by_ramdezz_glove.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*view_glove.bmp*/"view_glove.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*view_finger.bmp*/"view_finger.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*view_skin.BMP*/"view_skin.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*view_skin.bmp*/"view_skin.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*hands.bmp*/"hands.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_HighQ_Hand_512.BMP*/"CSO_HighQ_Hand_512.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*HighQ_Hand_Long.bmp*/"HighQ_Hand_Long.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_Girl_Hand.bmp*/"CSO_Girl_Hand.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_Girl_Hand_Long.bmp*/"CSO_Girl_Hand_Long.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Arm.bmp*/"Arm.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Glove.bmp*/"Glove.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Thumbs.bmp*/"Thumbs.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_HighQ_Hand__Long_512.bmp*/"CSO_HighQ_Hand__Long_512.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*gordon_glove.BMP*/"gordon_glove.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*gordon_sleeve.BMP*/"gordon_sleeve.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*rubbergloveCHROME.bmp*/"rubbergloveCHROME.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*xbow_sleeve.bmp*/"xbow_sleeve.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*GLOVED_knuckle.bmp*/"GLOVED_knuckle.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*GLOVE_handpak.bmp.bmp*/"GLOVE_handpak.bmp.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_HighQ_Hand__Long_512.BMP*/"CSO_HighQ_Hand__Long_512.BMP");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*CSO_Girl_Hand_long.bmp*/"CSO_Girl_Hand_long.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*arms.bmp*/"arms.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*fingers.bmp*/"fingers.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*gloves.bmp*/"gloves.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*hand.bmp*/"hand.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*#512512cso_highq_hand__long_512.bmp*/"#512512cso_highq_hand__long_512.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Serzh_finger.bmp*/"Serzh_finger.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Serzh_skin.bmp*/"Serzh_skin.bmp");
	ViewModelTexture.push_back(Tex);

	sprintf(Tex.name, /*Serzh_glove.bmp*/"Serzh_glove.bmp");
	ViewModelTexture.push_back(Tex);
}
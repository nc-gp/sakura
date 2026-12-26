#include "../../../../client.h"

int Sakura::Sky::skyTextureIndex[6];
bool Sakura::Sky::skyTextureLoaded = false;
bool Sakura::Sky::skyChange = true;

void Sakura::Sky::RemoveTexture()
{
	int* gSkyTexNumber = c_Offset.FindSkyTexNumber();
	if (!gSkyTexNumber)
		return;

	for (unsigned int i = 0; i < 6; i++)
	{
		gSkyTexNumber[i] = Sakura::Sky::skyTextureIndex[i];
		Sakura::Sky::skyTextureIndex[i] = 0;
	}
}

void Sakura::Sky::ChangeTexture()
{
	if (!cvar.visual_sky || !Sakura::ScreenShot::IsVisuals())
	{
		if (Sakura::Sky::skyChange)
		{
			Sakura::Sky::RemoveTexture();
			Sakura::Sky::skyChange = false;
		}

		return;
	}

	if (!Sakura::Sky::skyTextureLoaded)
	{
		Sakura::Texture::Load(/*assets/skins/sky/rt.bmp*/"assets/skins/sky/rt.bmp", 20);
		Sakura::Texture::Load(/*assets/skins/sky/bk.bmp*/"assets/skins/sky/bk.bmp", 21);
		Sakura::Texture::Load(/*assets/skins/sky/lf.bmp*/"assets/skins/sky/lf.bmp", 22);
		Sakura::Texture::Load(/*assets/skins/sky/ft.bmp*/"assets/skins/sky/ft.bmp", 23);
		Sakura::Texture::Load(/*assets/skins/sky/up.bmp*/"assets/skins/sky/up.bmp", 24);
		Sakura::Texture::Load(/*assets/skins/sky/dn.bmp*/"assets/skins/sky/dn.bmp", 25);

		Sakura::Sky::skyTextureLoaded = true;
	}

	if (!Sakura::Sky::skyChange)
	{
		int* gSkyTexNumber = c_Offset.FindSkyTexNumber();
		if (!gSkyTexNumber)
			return;

		for (unsigned int i = 0; i < 6; i++)
		{
			if (!skyTextureIndex[i])
			{
				skyTextureIndex[i] = gSkyTexNumber[i];
				gSkyTexNumber[i] = Sakura::Texture::texture_id[i + 20];
			}
			else if (!Sakura::Sky::skyTextureLoaded)
				gSkyTexNumber[i] = Sakura::Texture::texture_id[i + 20];
		}

		Sakura::Sky::skyChange = true;
	}
}
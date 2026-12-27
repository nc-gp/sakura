#include "../../client.h"

bool Sakura::Sound::soundInit = false;

void Sakura::Sound::Init()
{
	BASS::bass_lib_handle = BASS::bass_lib.LoadFromMemory(bass_dll_image, sizeof(bass_dll_image));

	if (soundInit)
		return;

	if (!BASS_Init(-1, 44100, 0, 0, NULL))
	{
		Sakura::Log::File(/*Failed to init sound: %i*/"Failed to init sound: %i", BASS_ErrorGetCode());
		soundInit = true;
		return;
	}

	Sakura::Lua::Dispatch(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_INIT_BASS);

	soundInit = true;
}

void Sakura::Sound::Free()
{
	if (Sakura::Lua::Sounds.size() > 0)
	{
		for (auto& sound : Sakura::Lua::Sounds)
		{
			BASS_SampleFree(sound);
		}

		Sakura::Lua::Sounds.clear();
	}

	BASS_Free();
}

void Sakura::Sound::ReInit()
{
	Free();
	soundInit = false;
	Init();
}
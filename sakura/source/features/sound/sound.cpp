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

	char filename[256];

	sprintf(filename, "%s%s", Sakura::CheatDir, /*assets/sounds/headshot.wav*/"assets/sounds/headshot.wav");
	Sakura::Sound::Headshot = BASS_StreamCreateFile(false, filename, 0, 0, 0);

	sprintf(filename, "%s%s", Sakura::CheatDir, /*assets/sounds/doublekill.wav*/"assets/sounds/doublekill.wav");
	Sakura::Sound::DoubleKill = BASS_StreamCreateFile(false, filename, 0, 0, 0);

	sprintf(filename, "%s%s", Sakura::CheatDir, /*assets/sounds/triplekill.wav*/"assets/sounds/triplekill.wav");
	Sakura::Sound::TripleKill = BASS_StreamCreateFile(false, filename, 0, 0, 0);

	sprintf(filename, "%s%s", Sakura::CheatDir, /*assets/sounds/monsterkill.wav*/"assets/sounds/monsterkill.wav");
	Sakura::Sound::MonsterKill = BASS_StreamCreateFile(false, filename, 0, 0, 0);

	Sakura::Lua::Dispatch(Sakura::Lua::SAKURA_CALLBACK_TYPE::SAKURA_CALLBACK_AT_INIT_BASS);

	soundInit = true;
}

void Sakura::Sound::Free()
{
	BASS_StreamFree(Headshot);
	BASS_StreamFree(DoubleKill);
	BASS_StreamFree(TripleKill);
	BASS_StreamFree(MonsterKill);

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
#include "../../client.h"

int IdHook::FirstKillPlayer[33];

void IdHook::ClearPlayer()
{
	for (size_t i = 0; i < 33; ++i)
		FirstKillPlayer[i] = IDHOOK_PLAYER_NONE;
}
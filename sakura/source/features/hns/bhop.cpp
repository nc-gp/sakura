#include "../../client.h"

int Sakura::HNS::BunnyHop::FramesOnGround = 0;
bool Sakura::HNS::BunnyHop::Active = false;

// Emulates mouse-wheel bunnyhop: each jump is a single +jump pulse followed
// by a released command, so IN_JUMP is never held across consecutive commands
// (the engine refuses to jump while oldbuttons still has IN_JUMP set).
void Sakura::HNS::BunnyHop::Logic(usercmd_s* cmd)
{
	static bool jump_sent = false;

	if (!cvar.kz_bhop || !Active)
	{
		jump_sent = false;
		FramesOnGround = 0;
		return;
	}

	cmd->buttons &= ~IN_JUMP;

	// Keep one command free of IN_JUMP after every jump pulse (the -jump part
	// of a scroll wheel tick).
	if (jump_sent)
	{
		jump_sent = false;
		return;
	}

	if (pmove->flags & FL_ONGROUND)
	{
		const int randPercentage = rand() % 100;
		bool shouldJump = randPercentage <= cvar.kz_bhop_ideal_percentage;

		if (!shouldJump)
		{
			FramesOnGround++;

			if (FramesOnGround >= cvar.kz_bhop_frames_on_ground)
				shouldJump = true;
		}

		if (shouldJump)
		{
			cmd->buttons |= IN_JUMP;
			jump_sent = true;
			FramesOnGround = 0;
		}
	}
	else
		FramesOnGround = 0;
}
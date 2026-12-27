#ifndef _FRAME_CONTEXT_
#define _FRAME_CONTEXT_

namespace Sakura
{
	struct FrameContext
	{
		std::vector<playeraim_t> PlayerAim;
		std::vector<playerbone_t> PlayerBone;
		std::vector<playerhitbox_t> PlayerHitbox;
		std::vector<playerhitboxnum_t> PlayerHitboxNum;
		std::vector<playeresp_t> PlayerEsp;
		std::vector<worldesp_t> WorldEsp;
		std::vector<worldbone_t> WorldBone;
		std::vector<worldhitbox_t> WorldHitbox;

		void Reset();
	};

	FrameContext& Frame();
}

#endif

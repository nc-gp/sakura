#include "../client.h"

namespace
{
	Sakura::FrameContext g_frame;
}

void Sakura::FrameContext::Reset()
{
	PlayerAim.clear();
	PlayerBone.clear();
	PlayerHitbox.clear();
	PlayerHitboxNum.clear();
	PlayerEsp.clear();
	WorldEsp.clear();
	WorldBone.clear();
	WorldHitbox.clear();
}

Sakura::FrameContext& Sakura::Frame()
{
	return g_frame;
}

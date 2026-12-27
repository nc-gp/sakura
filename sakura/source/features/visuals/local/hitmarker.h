#pragma once

namespace Hitmarker
{
	enum HitGroup
	{
		HitGroupGeneric = 0,
		HitGroupHead = 1,
		HitGroupChest = 2,
		HitGroupStomach = 3,
		HitGroupLeftArm = 4,
		HitGroupRightArm = 5,
		HitGroupLeftLeg = 6,
		HitGroupRightLeg = 7,
	};

	void AddHit(int damage, int hitGroup);
	void Draw();
}

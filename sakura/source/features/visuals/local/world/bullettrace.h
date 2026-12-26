#pragma once

namespace BulletTrace
{
	void Local(struct usercmd_s* cmd);
	void Enemy(struct cl_entity_s* ent);
	bool Hook();
};

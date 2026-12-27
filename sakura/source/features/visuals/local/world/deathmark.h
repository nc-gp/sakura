#pragma once

extern bool DM_Once[33];

namespace DeathMark
{
	void Trigger(int playerIndex);
	void Clear(int playerIndex);
	void Reset();
	void Update(double currentTime);
	void AddVisibleEntities();
	bool IsMarkEntity(const cl_entity_s* ent);
}

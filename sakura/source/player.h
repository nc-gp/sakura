#ifndef _PLAYERS_
#define _PLAYERS_

#include <cstdint>

#define MAX_PLAYER_NAME_LENGTH	32
#define TEAM_TT 1
#define TEAM_CT 2

class PlayerInfoLocal
{
public:
	int iFOV = 0;
	int iTeam = 0;
	int iPrevHealth = 0;
	int iPostHealth = 0;

	short sLerpMSec = 0;

	float flGroundangle = 0.0f;
	float flHeightorigin = 0.0f;
	float m_flFrameTime = 0.0f;

	bool bScoped = false;

	Vector vPrevForward;
	Vector vPostForward;
	Vector vNoSpreadAngle;
	Vector vNoRecoilAngle;
	Vector vPunchangle;

	cl_entity_s* ViewModel = nullptr;

	CBasePlayerWeapon weapon = {};
};
extern PlayerInfoLocal g_Local;

class PlayerInfo
{
public:
	bool deathMark = false;
	bool deathHeadshot = false;
	bool bAliveInScoreTab = false;
	bool bVip = false;
	int iHealth = 0;
	int iTeam = 0;
	uint64_t deathTime = 0;

	Vector vEye;
	cl_entity_s playerHistory;
	cl_entity_s playerDeathMark[2];
};
extern PlayerInfo g_Player[33];

namespace Sakura
{
	namespace Player
	{
		namespace Local
		{
			bool IsAlive();
			bool InGame();
			void Update(const float frametime, const usercmd_s* cmd);
			void RunCommands();
		};

		bool IsAlive(const int index);
	};
};

extern unsigned int Cstrike_SequenceInfo[];

#endif
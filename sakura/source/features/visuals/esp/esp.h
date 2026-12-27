#ifndef _ESP_
#define _ESP_

struct esphitbox_t
{
	Vector HitboxMulti[8];
};

struct espbone_t
{
	Vector Bone;
};

struct playeresp_t
{
	int index = 0;
	int sequence = 0;
	int weaponmodel = 0;
	char model[MAX_MODEL_NAME] = {};
	Vector origin;
	std::vector<esphitbox_t> PlayerEspHitbox;
};
extern std::vector<playeresp_t> PlayerEsp;

struct worldesp_t
{
	int index = 0;
	Vector origin;
	char name[MAX_MODEL_NAME] = {};
	std::vector<esphitbox_t> WorldEspHitbox;
};
extern std::vector<worldesp_t> WorldEsp;

struct worldespprev_t
{
	Vector origin;
	std::vector<esphitbox_t> WorldEspHitbox;
	std::vector<espbone_t> WorldEspBone;
};
extern std::vector<worldespprev_t> WorldEspPrev;

namespace Sakura
{
	namespace Esp
	{
		namespace Player
		{
			void DrawBox(const float x, const float y, const float w, const float h, const ImRGBA color);
			void DrawHealth(const int index, const float x, const float y, const float h);
			void ResetHealth(const int index);
			void DrawVip(const int index, const float x, const float y);
			void DrawReload(const int index, const int sequence, const float x, const float y);
			void DrawName(const int index, const float x, const float y);
			void DrawWeapon(const int weaponId, const float x, const float y);
			void DrawModel(const char* model, const float x, const float y);
			void Draw();
		};

		namespace World
		{
			void DrawBox(const float x, const float y, const float w, const float h);
			void DrawName(const int index, const float x, const float y, const ImU32 color);
			void DrawModel(const char* name, const float x, const float y, const ImU32 white);
			void Draw();
		};
	};
};

#endif
#include "../../client.h"

int Sakura::Lua::ScriptsCount = 0;
int Sakura::Lua::currentScriptIndex = 0;

std::vector<Sakura::Lua::LuaScripts> Sakura::Lua::scripts;

std::vector<HSAMPLE> Sakura::Lua::Sounds;

Vector Sakura::Lua::Game::vLastConvertedVector(0, 0, 0);


namespace
{
	cl_entity_s* LuaEntityAt(const int index)
	{
		if (index < 0 || index >= MAX_EDICTS || !g_Engine.GetEntityByIndex)
			return nullptr;

		return g_Engine.GetEntityByIndex(index);
	}

	cl_entity_s* LuaPlayerEntityAt(const int index)
	{
		if (index < 1 || index >= 32)
			return nullptr;

		return LuaEntityAt(index);
	}

	bool ParseLuaTraceArgs(lua_State* L, Vector& start, Vector& end, int& ignoreEntity, int& flags)
	{
		const int argc = lua_gettop(L);

		if (argc < 2)
		{
			luaL_error(L, "Trace expects start and end Vector arguments");
			return false;
		}

		if (!luabridge::Stack<Vector>::isInstance(L, 1) || !luabridge::Stack<Vector>::isInstance(L, 2))
		{
			luaL_error(L, "Trace start and end must be Vector objects");
			return false;
		}

		start = luabridge::Stack<Vector>::get(L, 1);
		end = luabridge::Stack<Vector>::get(L, 2);

		ignoreEntity = -1;
		if (argc >= 3 && !lua_isnil(L, 3))
			ignoreEntity = static_cast<int>(luaL_checkinteger(L, 3));

		flags = PM_GLASS_IGNORE;
		if (argc >= 4 && !lua_isnil(L, 4))
			flags = static_cast<int>(luaL_checkinteger(L, 4));

		return true;
	}

	Sakura::Lua::TraceResult RunLuaTrace(const Vector& start, const Vector& end, const int ignoreEntity, const int flags)
	{
		Sakura::Lua::TraceResult result;
		result.endpos = end;
		result.fraction = 1.0f;

		if (!pmove || !g_Engine.pEventAPI || !g_Engine.pEventAPI->EV_PlayerTrace)
			return result;

		pmtrace_t tr;
		memset(&tr, 0, sizeof(tr));
		tr.fraction = 1.0f;

		Vector startCopy = start;
		Vector endCopy = end;
		g_Engine.pEventAPI->EV_PlayerTrace((float*)&startCopy, (float*)&endCopy, flags, ignoreEntity, &tr);

		result.fraction = tr.fraction;
		result.endpos = Vector(tr.endpos[0], tr.endpos[1], tr.endpos[2]);
		result.normal = Vector(tr.plane.normal[0], tr.plane.normal[1], tr.plane.normal[2]);
		result.startsolid = tr.startsolid != 0;
		result.allsolid = tr.allsolid != 0;
		result.inopen = tr.inopen != 0;
		result.inwater = tr.inwater != 0;
		result.hitgroup = tr.hitgroup;

		if (g_Engine.pEventAPI->EV_IndexFromTrace)
			result.entity = g_Engine.pEventAPI->EV_IndexFromTrace(&tr);

		if (g_Engine.pEventAPI->EV_TraceTexture && g_Engine.pEventAPI->EV_IndexFromTrace)
			result.textureType = static_cast<int>(Sakura::Texture::GetTextureType(&tr, (float*)&startCopy, (float*)&endCopy));

		return result;
	}
}

const char* Sakura::Lua::CallbackName(const SAKURA_CALLBACK_TYPE type)
{
	switch (type)
	{
	case SAKURA_CALLBACK_AT_RENDERING_MENU: return "On Menu Render";
	case SAKURA_CALLBACK_AT_RENDERING_WINDOW: return "On Window Render";
	case SAKURA_CALLBACK_AT_RENDERING_BACKGROUND: return "On Background Render";
	case SAKURA_CALLBACK_AT_CLIENT_MOVE: return "On Create Move";
	case SAKURA_CALLBACK_AT_CLIENT_BIND: return "On Key Bind";
	case SAKURA_CALLBACK_AT_DEATH_MESSAGE: return "On Death";
	case SAKURA_CALLBACK_AT_RESETHUD_MESSAGE: return "On New Round";
	case SAKURA_CALLBACK_AT_DAMAGE_MESSAGE: return "On Damage";
	case SAKURA_CALLBACK_AT_ADDENTITY: return "On Add Entity";
	case SAKURA_CALLBACK_AT_INIT_BASS: return "On Init Sound";
	case SAKURA_CALLBACK_AT_DYNAMICSOUND: return "Dynamic Sound";
	default: return "Unknown";
	}
}

void Sakura::Lua::Hooks::RegisterCallBack(UINT type, luabridge::LuaRef f)
{
	if (type < 0 || type >= SAKURA_CALLBACK_ALL_CALLBACKS)
		return;

	if (currentScriptIndex < 0 || currentScriptIndex >= (int)Sakura::Lua::scripts.size())
	{
		Sakura::Log::File("Lua Hooks.Register ignored: no active script context");
		return;
	}

	Sakura::Lua::scripts[currentScriptIndex].RegisterCallback(type, f);
}

void Sakura::Lua::Game::SendPacket(bool status)
{
	bSendpacket(status);
}

DWORD Sakura::Lua::Game::InitSound(const char* filename)
{
	char temp[256];
	sprintf(temp, "%s%s", Sakura::CheatDir, filename);

	HSAMPLE sample = BASS_SampleLoad(false, temp, 0, 0, 60000, 0);

	if (!sample)
		Sakura::Log::File("Failed to load sound '%s' from lua. Error code: %i.", filename, BASS_ErrorGetCode());

	Sounds.push_back(sample);

	return sample;
}

void Sakura::Lua::Game::SoundPlay(DWORD sound, const float volume)
{
	BASS_SAMPLE sampleInfo;
	BASS_SampleGetInfo(sound, &sampleInfo);

	sampleInfo.volume = volume;
	BASS_SampleSetInfo(sound, &sampleInfo);

	HCHANNEL channel = BASS_SampleGetChannel(sound, false);

	BASS_ChannelPlay(channel, false);
}

bool Sakura::Lua::Game::CreateVisibleEntity(const int entityType, const int entityIndexToCopy, Vector origin, const bool checkPlayerEntity)
{
	cl_entity_s* entity = g_Engine.GetEntityByIndex(entityIndexToCopy);

	if (!entity)
		return false;

	if (checkPlayerEntity && !entity->player)
		return false;

	entity->origin = origin;

	g_Engine.CL_CreateVisibleEntity(entityType, entity);

	return true;
}

void Sakura::Lua::Game::CreateBeamPoint(Vector start, Vector end, const ImColor color, const float life, const float width, const float amplitude, const float speed, const int startFrame, const float framerate)
{
	int beamindex = g_Engine.pEventAPI->EV_FindModelIndex("sprites/laserbeam.spr");
	if (beamindex <= 0)
		return;

	// Very short lifetimes (the old default was 0.001s) expire before the
	// next frame is rendered when called from Lua render callbacks.
	float beamLife = life;
	if (beamLife < 0.05f)
		beamLife = 0.05f;

	float beamWidth = width;
	if (beamWidth <= 0.0f)
		beamWidth = 1.0f;

	g_Engine.pEfxAPI->R_BeamPoints(start, end, beamindex, beamLife, beamWidth, amplitude, color.Value.w, speed, startFrame, framerate, color.Value.x, color.Value.y, color.Value.z);
}

int Sakura::Lua::Game::CreateBeamPointLua(lua_State* L)
{
	const int argc = lua_gettop(L);

	if (argc < 2)
		return luaL_error(L, "Game.CreateBeamPoint expects at least a start and end vector");

	if (!luabridge::Stack<Vector>::isInstance(L, 1) || !luabridge::Stack<Vector>::isInstance(L, 2))
		return luaL_error(L, "Game.CreateBeamPoint: start and end must be Vector objects");

	Vector start = luabridge::Stack<Vector>::get(L, 1);
	Vector end = luabridge::Stack<Vector>::get(L, 2);

	ImColor color(255, 255, 255, 255);
	if (argc >= 3 && !lua_isnil(L, 3))
	{
		if (!luabridge::Stack<ImColor>::isInstance(L, 3))
			return luaL_error(L, "Game.CreateBeamPoint: color must be an ImColor object");
		color = luabridge::Stack<ImColor>::get(L, 3);
	}

	auto opt_number = [&](const int index, const float fallback) -> float
	{
		if (argc >= index && !lua_isnil(L, index))
			return static_cast<float>(luaL_checknumber(L, index));
		return fallback;
	};

	auto opt_int = [&](const int index, const int fallback) -> int
	{
		if (argc >= index && !lua_isnil(L, index))
			return static_cast<int>(luaL_checkinteger(L, index));
		return fallback;
	};

	const float life = opt_number(4, 0.1f);
	const float width = opt_number(5, 1.0f);
	const float amplitude = opt_number(6, 0.0f);
	const float speed = opt_number(7, 2.0f);
	const int startFrame = opt_int(8, 0);
	const float framerate = opt_number(9, 0.0f);

	CreateBeamPoint(start, end, color, life, width, amplitude, speed, startFrame, framerate);
	return 0;
}

bool Sakura::Lua::Game::WorldToScreen(Vector& in)
{
	return ::WorldToScreen((float*)in, (float*)Sakura::Lua::Game::vLastConvertedVector);
}

Vector Sakura::Lua::Game::GetLastConvertedToScreenVector()
{
	return Sakura::Lua::Game::vLastConvertedVector;
}

DWORD Sakura::Lua::Game::GetTime()
{
	return GetTickCount();
}

float Sakura::Lua::Game::GetClientTime()
{
	return g_Engine.GetClientTime();
}

int Sakura::Lua::LocalPlayer::GetIndex()
{
	return pmove->player_index + 1;
}

int Sakura::Lua::LocalPlayer::GetTeam()
{
	return g_Local.iTeam;
}

int Sakura::Lua::LocalPlayer::GetFlags()
{
	return pmove->flags;
}

int Sakura::Lua::LocalPlayer::GetHealth()
{
	return g_Local.iPrevHealth;
}

bool Sakura::Lua::LocalPlayer::CheckFlag(const int flag)
{
	return (pmove->flags & flag);
}

int Sakura::Lua::LocalPlayer::GetButtons()
{
	return pmove->cmd.buttons;
}

bool Sakura::Lua::LocalPlayer::CheckButton(const usercmd_s* cmd, const int button)
{
	return (cmd->buttons & button);
}

void Sakura::Lua::LocalPlayer::PressButton(usercmd_s* cmd, const int button)
{
	cmd->buttons |= button;
}

void Sakura::Lua::LocalPlayer::ReleaseButton(usercmd_s* cmd, const int button)
{
	cmd->buttons &= ~button;
}

bool Sakura::Lua::LocalPlayer::IsAlive()
{
	return Sakura::Player::Local::IsAlive();
}

bool Sakura::Lua::LocalPlayer::IsScoped()
{
	return g_Local.bScoped;
}

void Sakura::Lua::LocalPlayer::FixMoveStart(usercmd_s* cmd)
{
	::FixMoveStart(cmd);
}

void Sakura::Lua::LocalPlayer::FixMoveEnd(usercmd_s* cmd)
{
	::FixMoveEnd(cmd);
}

Vector Sakura::Lua::LocalPlayer::GetOrigin()
{
	return pmove->origin;
}

Vector Sakura::Lua::LocalPlayer::GetViewAngles()
{
	return pmove->angles;
}

void Sakura::Lua::LocalPlayer::SetViewAngles(Vector angles)
{
	pmove->angles = angles;
}

Vector Sakura::Lua::LocalPlayer::GetEyePosition()
{
	return pmove->origin + pmove->view_ofs;
}

Vector Sakura::Lua::LocalPlayer::GetVelocity()
{
	if (!pmove)
		return Vector();

	Vector velocity = pmove->velocity;
	return velocity;
}

Vector Sakura::Lua::LocalPlayer::GetBaseVelocity()
{
	if (!pmove)
		return Vector();

	Vector velocity = pmove->basevelocity;
	return velocity;
}

Vector Sakura::Lua::LocalPlayer::PredictOrigin(const float seconds)
{
	if (!pmove)
		return Vector();

	Vector origin = pmove->origin;
	Vector velocity = pmove->velocity;
	Vector baseVelocity = pmove->basevelocity;
	return origin + (velocity + baseVelocity) * seconds;
}

bool Sakura::Lua::LocalPlayer::IsSpectator()
{
	return pmove && pmove->spectator != 0;
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponKnife()
{
	return ::IsCurWeaponKnife();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponPistol()
{
	return ::IsCurWeaponPistol();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponNade()
{
	return ::IsCurWeaponNade();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponSniper()
{
	return ::IsCurWeaponSniper();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponRifle()
{
	return ::IsCurWeaponRifle();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponShotgun()
{
	return ::IsCurWeaponShotgun();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponMachineGun()
{
	return ::IsCurWeaponMachineGun();
}

bool Sakura::Lua::LocalPlayer::IsCurWeaponSubMachineGun()
{
	return ::IsCurWeaponSubMachineGun();
}

bool Sakura::Lua::LocalPlayer::IsFlashed()
{
	if (Sakura::Fade::Percentage > 0)
		return true;

	return false;
}

int Sakura::Lua::LocalPlayer::GetFlashPercentage()
{
	return static_cast<int>(Sakura::Fade::Percentage);
}

screenfade_t Sakura::Lua::LocalPlayer::GetScreenFade()
{
	return Sakura::Fade::Screen;
}

void Sakura::Lua::Game::ExecuteCommand(const char* command)
{
	if (!command)
		return;
	char _command[256];
	snprintf(_command, sizeof(_command), "%s", command);
	g_Engine.pfnClientCmd(_command);
}

std::string Sakura::Lua::Game::GetCommandString(const char* command)
{
	if (!command)
		return std::string();
	char _command[256];
	snprintf(_command, sizeof(_command), "%s", command);
	return g_Engine.pfnGetCvarString(_command);
}

float Sakura::Lua::Game::GetCommandFloat(const char* command)
{
	if (!command)
		return 0.0f;
	char _command[256];
	snprintf(_command, sizeof(_command), "%s", command);
	return g_Engine.pfnGetCvarFloat(_command);
}

int Sakura::Lua::Game::GetCommandInt(const char* command)
{
	if (!command)
		return 0;
	char _command[256];
	snprintf(_command, sizeof(_command), "%s", command);
	return static_cast<int>(g_Engine.pfnGetCvarFloat(_command));
}

int Sakura::Lua::Player::GetTeam(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	return g_Player[index].iTeam;
}

Vector Sakura::Lua::Player::GetOrigin(const int index)
{
	if (index < 1 || index >= 32)
		return Vector(9999, 0, 0);

	cl_entity_s* player = g_Engine.GetEntityByIndex(index);

	if (!player)
		return Vector(9999, 0, 0);

	return player->origin;
}

int Sakura::Lua::Player::GetHealth(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	return g_Player[index].iHealth;
}

std::string Sakura::Lua::Player::GetName(const int index)
{
	if (index < 1 || index >= 32)
		return "Unknown";

	player_info_s* player = g_Studio.PlayerInfo(index - 1);

	if (!player)
		return "Unknown";

	return player->name;
}

std::string Sakura::Lua::Player::GetModelName(const int index)
{
	if (index < 1 || index >= 32)
		return "Unknown";

	model_s* model = g_Studio.SetupPlayerModel(index - 1);
	if (!model || !model->name)
		return "Unknown";

	return Sakura::Strings::getfilename(model->name);
}

int Sakura::Lua::Player::GetDistance(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	cl_entity_s* player = g_Engine.GetEntityByIndex(index);

	if (!player)
		return 0;

	Vector vDifference = player->origin - Sakura::Lua::LocalPlayer::GetEyePosition();
	int iDistance = int(vDifference.Length() / 22.0f);
	return iDistance;
}

float Sakura::Lua::Player::GetActualDistance(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	cl_entity_s* player = g_Engine.GetEntityByIndex(index);

	if (!player)
		return 0;

	Vector vDifference = player->origin - Sakura::Lua::LocalPlayer::GetEyePosition();
	return vDifference.Length();
}

int Sakura::Lua::Player::GetPing(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	player_info_s* player = g_Studio.PlayerInfo(index - 1);

	if (!player)
		return 0;

	return player->ping;
}

bool Sakura::Lua::Player::IsAlive(const int index)
{
	if (index < 1 || index >= 32)
		return 0;

	return ::Sakura::Player::IsAlive(index);
}

void Sakura::Lua::Notify::Create(const char* szTitle, const int secondsDisplay = 3)
{
	Toast::Create(secondsDisplay, szTitle);
}

void Sakura::Lua::ImGui::Window(const char* szTitle, ImGuiWindowFlags flags, luabridge::LuaRef lfFunction)
{
	if (::ImGui::Begin(szTitle, 0, flags))
	{
		try
		{
			lfFunction();
		}
		catch (luabridge::LuaException const& error)
		{
			Sakura::Lua::Error("Error has occurred in the lua \"Window Create\" script: %s", error.what());
		}
	}
	::ImGui::End();
}

void Sakura::Lua::ImGui::Text(const char* szText)
{
	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	::ImGui::PushStyleColor(ImGuiCol_Text, Sakura::Menu::Ui::TextColor(alpha));
	::ImGui::TextUnformatted(szText ? szText : "");
	::ImGui::PopStyleColor();
}

bool Sakura::Lua::ImGui::Button(const char* szText)
{
	return Sakura::Menu::Widgets::LuaButton(szText);
}

bool Sakura::Lua::ImGui::Checkbox(const char* szText, bool bCurrentValue)
{
	return Sakura::Menu::Widgets::LuaCheckbox(szText, bCurrentValue);
}

void Sakura::Lua::ImGui::SameLine()
{
	::ImGui::SameLine();
}

void Sakura::Lua::ImGui::Spacing()
{
	::ImGui::Spacing();
}

int Sakura::Lua::ImGui::Combo(const char* szText, int iCurrentValue, const char* szOptions)
{
	return Sakura::Menu::Widgets::LuaCombo(szText, iCurrentValue, szOptions);
}

int Sakura::Lua::ImGui::SliderInt(const char* szText, int iTheValue, int iMinimum, int iMaximum)
{
	return Sakura::Menu::Widgets::LuaSliderInt(szText, iTheValue, iMinimum, iMaximum);
}

float Sakura::Lua::ImGui::KeyBind(const char* szText, int iKey)
{
	return Sakura::Menu::Widgets::LuaKeyBind(szText, iKey);
}

ImColor Sakura::Lua::ImGui::Color(const char* szText, ImColor& color)
{
	::Sakura::Menu::Widgets::ColorEdit(szText, (float*)&color, ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar);
	return color;
}

ImVec2 Sakura::Lua::ImGui::CalcTextSize(const char* label)
{
	return ::ImGui::CalcTextSize(label);
}

ImVec2 Sakura::Lua::ImGui::GetWindowSize()
{
	return ::ImGui::GetWindowSize();
}

void Sakura::Lua::ImGui::Drawings::AddRect(ImVec2& start, ImVec2& end, ImColor& color, float rounding, int flags, float thickness)
{
	::ImGui::GetWindowDrawList()->AddRect(start, end, color, rounding, flags, thickness);
}

void Sakura::Lua::ImGui::Drawings::AddLine(ImVec2& start, ImVec2& end, ImColor& color, float thickness)
{
	::ImGui::GetWindowDrawList()->AddLine(start, end, color, thickness);
}

void Sakura::Lua::ImGui::Drawings::AddText(ImVec2& position, ImColor& color, const char* szText)
{
	::ImGui::GetWindowDrawList()->AddText(position, color, szText);
}

void Sakura::Lua::ImGui::Drawings::AddRectFilled(ImVec2& start, ImVec2& end, ImColor& color, float rounding, int corners)
{
	::ImGui::GetWindowDrawList()->AddRectFilled(start, end, color, rounding, corners);
}

Vector Sakura::Lua::Player::GetAngles(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector();

	return player->angles;
}

Vector Sakura::Lua::Player::GetVelocity(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector();

	Vector velocity = player->curstate.velocity;
	return velocity;
}

Vector Sakura::Lua::Player::GetBaseVelocity(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector();

	Vector velocity = player->curstate.basevelocity;
	return velocity;
}

Vector Sakura::Lua::Player::GetMins(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector();

	Vector mins = player->curstate.mins;
	return mins;
}

Vector Sakura::Lua::Player::GetMaxs(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector();

	Vector maxs = player->curstate.maxs;
	return maxs;
}

Vector Sakura::Lua::Player::PredictOrigin(const int index, const float seconds)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	if (!player)
		return Vector(9999, 0, 0);

	Vector origin = player->origin;
	Vector velocity = player->curstate.velocity;
	Vector baseVelocity = player->curstate.basevelocity;
	return origin + (velocity + baseVelocity) * seconds;
}

bool Sakura::Lua::Player::IsSpectator(const int index)
{
	cl_entity_s* player = LuaPlayerEntityAt(index);
	return player && player->curstate.spectator != 0;
}

bool Sakura::Lua::Entity::IsValid(const int index)
{
	return LuaEntityAt(index) != nullptr;
}

bool Sakura::Lua::Entity::IsPlayer(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity && entity->player != 0;
}

bool Sakura::Lua::Entity::IsSpectator(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity && entity->curstate.spectator != 0;
}

Vector Sakura::Lua::Entity::GetOrigin(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity ? Vector(entity->origin) : Vector(9999, 0, 0);
}

Vector Sakura::Lua::Entity::GetAngles(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector();

	return entity->angles;
}

Vector Sakura::Lua::Entity::GetVelocity(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector();

	Vector velocity = entity->curstate.velocity;
	return velocity;
}

Vector Sakura::Lua::Entity::GetBaseVelocity(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector();

	Vector velocity = entity->curstate.basevelocity;
	return velocity;
}

Vector Sakura::Lua::Entity::GetMins(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector();

	Vector mins = entity->curstate.mins;
	return mins;
}

Vector Sakura::Lua::Entity::GetMaxs(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector();

	Vector maxs = entity->curstate.maxs;
	return maxs;
}

Vector Sakura::Lua::Entity::PredictOrigin(const int index, const float seconds)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity)
		return Vector(9999, 0, 0);

	Vector origin = entity->origin;
	Vector velocity = entity->curstate.velocity;
	Vector baseVelocity = entity->curstate.basevelocity;
	return origin + (velocity + baseVelocity) * seconds;
}

int Sakura::Lua::Entity::GetHealth(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity ? entity->curstate.health : 0;
}

int Sakura::Lua::Entity::GetTeam(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity ? entity->curstate.team : 0;
}

int Sakura::Lua::Entity::GetOwner(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity ? entity->curstate.owner : 0;
}

int Sakura::Lua::Entity::GetSequence(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	return entity ? entity->curstate.sequence : 0;
}

std::string Sakura::Lua::Entity::GetModelName(const int index)
{
	cl_entity_s* entity = LuaEntityAt(index);
	if (!entity || !entity->model || !entity->model->name)
		return "Unknown";

	return Sakura::Strings::getfilename(entity->model->name);
}

Sakura::Lua::TraceResult Sakura::Lua::Trace::Line(const Vector& start, const Vector& end, const int ignoreEntity, const int flags)
{
	return RunLuaTrace(start, end, ignoreEntity, flags);
}

bool Sakura::Lua::Trace::Visible(const Vector& start, const Vector& end, const int ignoreEntity, const int flags)
{
	const TraceResult result = RunLuaTrace(start, end, ignoreEntity, flags);
	return pmove && result.fraction >= 0.999f && !result.startsolid && !result.allsolid;
}

int Sakura::Lua::Trace::LineLua(lua_State* L)
{
	Vector start, end;
	int ignoreEntity = -1;
	int flags = PM_GLASS_IGNORE;
	if (!ParseLuaTraceArgs(L, start, end, ignoreEntity, flags))
		return 0;

	const TraceResult result = RunLuaTrace(start, end, ignoreEntity, flags);
	luabridge::Stack<TraceResult>::push(L, result);
	return 1;
}

int Sakura::Lua::Trace::VisibleLua(lua_State* L)
{
	Vector start, end;
	int ignoreEntity = -1;
	int flags = PM_GLASS_IGNORE;
	if (!ParseLuaTraceArgs(L, start, end, ignoreEntity, flags))
		return 0;

	const TraceResult result = RunLuaTrace(start, end, ignoreEntity, flags);
	const bool visible = pmove && result.fraction >= 0.999f && !result.startsolid && !result.allsolid;
	lua_pushboolean(L, visible ? 1 : 0);
	return 1;
}

void Sakura::Lua::Log::File(const char* text)
{
	::Sakura::Log::File(text);
}

void Sakura::Lua::Log::Console(const char* text)
{
	::Sakura::Log::Console(text);
}
static std::string LuaSettingsPath(const std::string& scriptName)
{
	return std::string(Sakura::CheatDir) + "\\scripts\\settings\\" + scriptName + ".ini";
}

void Sakura::Lua::LuaScripts::LoadSettings()
{
	settings_.clear();

	std::ifstream file(LuaSettingsPath(name_));

	if (!file.is_open())
		return;

	std::string line;
	while (std::getline(file, line))
	{
		if (line.empty() || line[0] == '#' || line[0] == ';')
			continue;

		const size_t separator = line.find('=');

		if (separator == std::string::npos)
			continue;

		settings_[line.substr(0, separator)] = (float)atof(line.substr(separator + 1).c_str());
	}
}

void Sakura::Lua::LuaScripts::SaveSettings()
{
	const std::string dir = std::string(Sakura::CheatDir) + "\\scripts\\settings";

	std::error_code ec;
	std::filesystem::create_directories(dir, ec);

	std::ofstream file(LuaSettingsPath(name_));

	if (!file.is_open())
	{
		Sakura::Log::File("Failed to save settings for Lua script '%s'", name_.c_str());
		return;
	}

	for (const auto& [key, value] : settings_)
		file << key << '=' << value << '\n';
}

static Sakura::Lua::LuaScripts* CurrentScript()
{
	if (Sakura::Lua::currentScriptIndex < 0 || Sakura::Lua::currentScriptIndex >= (int)Sakura::Lua::scripts.size())
		return nullptr;

	return &Sakura::Lua::scripts[Sakura::Lua::currentScriptIndex];
}

static std::map<std::string, float>& CurrentScriptSettings()
{
	static std::map<std::string, float> fallback;

	Sakura::Lua::LuaScripts* script = CurrentScript();
	return script ? script->GetSettings() : fallback;
}

static bool SaveSettingValue(const char* name, const float value)
{
	if (!name || !*name)
		return false;

	Sakura::Lua::LuaScripts* script = CurrentScript();
	if (!script)
	{
		Sakura::Log::File("Settings.Save ignored: no active script context for '%s'", name);
		return false;
	}

	script->GetSettings()[name] = value;
	script->SaveSettings();
	return true;
}

void Sakura::Lua::Settings::SaveInt(const char* name, int value)
{
	SaveSettingValue(name, (float)value);
}

void Sakura::Lua::Settings::SaveFloat(const char* name, float value)
{
	SaveSettingValue(name, value);
}

void Sakura::Lua::Settings::SaveBool(const char* name, bool value)
{
	SaveSettingValue(name, value ? 1.0f : 0.0f);
}

int Sakura::Lua::Settings::LoadInt(const char* name, const int value)
{
	if (!name || !*name)
		return value;

	auto& settings = CurrentScriptSettings();
	auto it = settings.find(name);
	return it == settings.end() ? value : (int)it->second;
}

float Sakura::Lua::Settings::LoadFloat(const char* name, const float value)
{
	if (!name || !*name)
		return value;

	auto& settings = CurrentScriptSettings();
	auto it = settings.find(name);
	return it == settings.end() ? value : it->second;
}

bool Sakura::Lua::Settings::LoadBool(const char* name, const bool value)
{
	if (!name || !*name)
		return value;

	auto& settings = CurrentScriptSettings();
	auto it = settings.find(name);
	return it == settings.end() ? value : it->second != 0.0f;
}

void Sakura::Lua::DynamicSound::ChangeNextSoundVolume(float volume)
{
	::Sakura::Esp::ChangeDynamicSoundVolume(volume);
}

void DefineLuaGlobal(lua_State* L, const char* name, int value)
{
	lua_pushinteger(L, value);
	lua_setglobal(L, name);
}

bool Sakura::Lua::Init(lua_State* L)
{
	luabridge::enableExceptions(L);
	luabridge::getGlobalNamespace(L)

		.beginClass<ImVec2>(/*ImVec2*/"ImVec2")
			.addConstructor<void(*)(float, float)>()
			.addProperty(/*x*/"x", &ImVec2::x)
			.addProperty(/*y*/"y", &ImVec2::y)
		.endClass()

		.beginClass<ImVec4>(/*ImVec4*/"ImVec4")
			.addConstructor<void(*)(float, float, float, float)>()
			.addProperty(/*x*/"x", &ImVec4::x)
			.addProperty(/*y*/"y", &ImVec4::y)
			.addProperty(/*z*/"z", &ImVec4::z)
			.addProperty(/*w*/"w", &ImVec4::w)
		.endClass()

		.beginClass<ImColor>(/*ImColor*/"ImColor")
			.addConstructor<void(*)(int, int, int, int)>()
			.addProperty(/*Value*/"Value", &ImColor::Value)
		.endClass()

		.beginClass<Vector2D>(/*Vector2D*/"Vector2D")
			.addConstructor<void(*)(float, float)>()
			.addProperty(/*x*/"x", &Vector2D::x)
			.addProperty(/*y*/"y", &Vector2D::y)
			.addFunction(/*Length*/"Length", &Vector2D::Length)
			.addFunction(/*Normalize*/"Normalize", &Vector2D::Normalize)
			.addFunction(/*__add*/"__add", &Vector2D::operator+)
			.addFunction(/*__sub*/"__sub", &Vector2D::operator-)
			.addFunction(/*__mul*/"__mul", &Vector2D::operator*)
			.addFunction(/*__div*/"__div", &Vector2D::operator/)
		.endClass()

		.beginClass<Vector>(/*Vector*/"Vector")
			.addConstructor<void(*)(float, float, float)>().addProperty(/*x*/"x", &Vector::x)
			.addProperty(/*y*/"y", &Vector::y)
			.addProperty(/*z*/"z", &Vector::z)
			.addFunction(/*Length*/"Length", &Vector::Length)
			.addFunction(/*Length2D*/"Length2D", &Vector::Length2D)
			.addFunction(/*Normalize*/"Normalize", &Vector::Normalize)
			.addFunction(/*IsZero*/"IsZero", &Vector::IsZero)
			.addFunction(/*IsZero2D*/"IsZero2D", &Vector::IsZero2D)
			.addFunction(/*Make2D*/"Make2D", &Vector::Make2D)
		.endClass()

		.beginClass<usercmd_s>(/*usercmd*/"usercmd")
			.addProperty(/*lerp_msec*/"lerp_msec", &usercmd_s::lerp_msec)
			.addProperty(/*msec*/"msec", &usercmd_s::msec)
			.addProperty(/*viewangles*/"viewangles", &usercmd_s::viewangles)
			.addProperty(/*forwardmove*/"forwardmove", &usercmd_s::forwardmove)
			.addProperty(/*sidemove*/"sidemove", &usercmd_s::sidemove)
			.addProperty(/*upmove*/"upmove", &usercmd_s::upmove)
			.addProperty(/*lightlevel*/"lightlevel", &usercmd_s::lightlevel)
			.addProperty(/*buttons*/"buttons", &usercmd_s::buttons)
			.addProperty(/*impulse*/"impulse", &usercmd_s::impulse)
			.addProperty(/*weaponselect*/"weaponselect", &usercmd_s::weaponselect)
			.addProperty(/*impact_index*/"impact_index", &usercmd_s::impact_index)
			.addProperty(/*impact_position*/"impact_position", &usercmd_s::impact_position)
		.endClass()

		.beginClass<CBasePlayerWeapon>(/*player_weapon*/"player_weapon")
			.addProperty(/*fire_delay*/"fire_delay", &CBasePlayerWeapon::m_bDelayFire)
			.addProperty(/*weapon_state*/"weapon_state", &CBasePlayerWeapon::m_iWeaponState)
			.addProperty(/*flags*/"flags", &CBasePlayerWeapon::m_iFlags)
			.addProperty(/*clip*/"clip", &CBasePlayerWeapon::m_iClip)
			.addProperty(/*id*/"id", &CBasePlayerWeapon::m_iWeaponID)
			.addProperty(/*in_reload*/"in_reload", &CBasePlayerWeapon::m_iInReload)
			.addProperty(/*penetration*/"penetration", &CBasePlayerWeapon::iPenetration)
			.addProperty(/*bullet_type*/"bullet_type", &CBasePlayerWeapon::iBulletType)
			.addProperty(/*damage_1*/"damage_1", &CBasePlayerWeapon::iDamage1)
			.addProperty(/*damage_2*/"damage_2", &CBasePlayerWeapon::iDamage2)
			.addProperty(/*shots_fired*/"shots_fired", &CBasePlayerWeapon::m_iShotsFired)
			.addProperty(/*user3*/"user3", &CBasePlayerWeapon::iuser3)
			.addProperty(/*prevtime*/"prevtime", &CBasePlayerWeapon::prevtime)
			.addProperty(/*curtime*/"curtime", &CBasePlayerWeapon::curtime)
			.addProperty(/*decrease_shots_fired*/"decrease_shots_fired", &CBasePlayerWeapon::m_flDecreaseShotsFired)
			.addProperty(/*accuracy*/"accuracy", &CBasePlayerWeapon::m_flAccuracy)
			.addProperty(/*spread*/"spread", &CBasePlayerWeapon::m_flSpread)
			.addProperty(/*next_primary_attack*/"next_primary_attack", &CBasePlayerWeapon::m_flNextPrimaryAttack)
			.addProperty(/*next_secondary_attack*/"next_secondary_attack", &CBasePlayerWeapon::m_flNextSecondaryAttack)
			.addProperty(/*next_attack*/"next_attack", &CBasePlayerWeapon::m_flNextAttack)
			.addProperty(/*penetration_distance*/"penetration_distance", &CBasePlayerWeapon::flPenetrationDistance)
			.addProperty(/*wall_pierce_1*/"wall_pierce_1", &CBasePlayerWeapon::flWallPierce1)
			.addProperty(/*wall_pierce_2*/"wall_pierce_2", &CBasePlayerWeapon::flWallPierce2)
		.endClass()

		.beginClass<screenfade_t>(/*screen_fade*/"screen_fade")
			.addProperty(/*speed*/"speed", &screenfade_t::fadeSpeed)
			.addProperty(/*_end*/"_end", &screenfade_t::fadeEnd)
			.addProperty(/*total_end*/"total_end", &screenfade_t::fadeTotalEnd)
			.addProperty(/*reset*/"reset", &screenfade_t::fadeReset)
			.addProperty(/*r*/"r", &screenfade_t::fader)
			.addProperty(/*g*/"g", &screenfade_t::fadeg)
			.addProperty(/*b*/"b", &screenfade_t::fadeb)
			.addProperty(/*a*/"a", &screenfade_t::fadealpha)
			.addProperty(/*flags*/"flags", &screenfade_t::fadeFlags)
		.endClass()
					
		.beginClass<Sakura::Lua::TraceResult>(/*trace_result*/"trace_result")
			.addProperty(/*fraction*/"fraction", &Sakura::Lua::TraceResult::fraction)
			.addProperty(/*endpos*/"endpos", &Sakura::Lua::TraceResult::endpos)
			.addProperty(/*normal*/"normal", &Sakura::Lua::TraceResult::normal)
			.addProperty(/*entity*/"entity", &Sakura::Lua::TraceResult::entity)
			.addProperty(/*hitgroup*/"hitgroup", &Sakura::Lua::TraceResult::hitgroup)
			.addProperty(/*textureType*/"textureType", &Sakura::Lua::TraceResult::textureType)
			.addProperty(/*startsolid*/"startsolid", &Sakura::Lua::TraceResult::startsolid)
			.addProperty(/*allsolid*/"allsolid", &Sakura::Lua::TraceResult::allsolid)
			.addProperty(/*inopen*/"inopen", &Sakura::Lua::TraceResult::inopen)
			.addProperty(/*inwater*/"inwater", &Sakura::Lua::TraceResult::inwater)
		.endClass()

		.beginNamespace(/*Hooks*/"Hooks")
			.addFunction(/*Register*/"Register", &Sakura::Lua::Hooks::RegisterCallBack)
		.endNamespace()

		.beginNamespace(/*Game*/"Game")
			.addFunction(/*WorldToScreen*/"WorldToScreen", &Sakura::Lua::Game::WorldToScreen)
			.addFunction(/*GameGetLastConvertedToScreenVector*/"GameGetLastConvertedToScreenVector", &Sakura::Lua::Game::GetLastConvertedToScreenVector)
			.addFunction(/*SendPacket*/"SendPacket", &Sakura::Lua::Game::SendPacket)
			.addFunction(/*LoadSound*/"LoadSound", &Sakura::Lua::Game::InitSound)
			.addFunction(/*PlaySound*/"PlaySound", &Sakura::Lua::Game::SoundPlay)
			.addFunction(/*GetTime*/"GetTime", &Sakura::Lua::Game::GetTime)
			.addFunction(/*GetClientTime*/"GetClientTime", &Sakura::Lua::Game::GetClientTime)
			.addFunction(/*CreateVisibleEntity*/"CreateVisibleEntity", &Sakura::Lua::Game::CreateVisibleEntity)
			.addCFunction(/*CreateBeamPoint*/"CreateBeamPoint", &Sakura::Lua::Game::CreateBeamPointLua)
			.addFunction(/*ChangeNextSoundVolume*/"ChangeNextSoundVolume", &Sakura::Lua::DynamicSound::ChangeNextSoundVolume)

			.addFunction(/*GetCommandString*/"GetCommandString", &Sakura::Lua::Game::GetCommandString)
			.addFunction(/*GetCommandFloat*/"GetCommandFloat", &Sakura::Lua::Game::GetCommandFloat)
			.addFunction(/*GetCommandInt*/"GetCommandInt", &Sakura::Lua::Game::GetCommandInt)
			.addFunction(/*ExecuteCommand*/"ExecuteCommand", &Sakura::Lua::Game::ExecuteCommand)
		.endNamespace()

		.beginNamespace(/*ImGui*/"ImGui")
			.addFunction(/*Window*/"Window", &Sakura::Lua::ImGui::Window)
			.addFunction(/*Text*/"Text", &Sakura::Lua::ImGui::Text)
			.addFunction(/*Button*/"Button", &Sakura::Lua::ImGui::Button)
			.addFunction(/*Checkbox*/"Checkbox", &Sakura::Lua::ImGui::Checkbox)
			.addFunction(/*SameLine*/"SameLine", &Sakura::Lua::ImGui::SameLine)
			.addFunction(/*Spacing*/"Spacing", &Sakura::Lua::ImGui::Spacing)
			.addFunction(/*Combo*/"Combo", &Sakura::Lua::ImGui::Combo)
			.addFunction(/*Slider*/"Slider", &Sakura::Lua::ImGui::SliderInt)
			.addFunction(/*KeyBind*/"KeyBind", &Sakura::Lua::ImGui::KeyBind)
			.addFunction(/*Color*/"Color", &Sakura::Lua::ImGui::Color)
			.addFunction(/*GetWindowSize*/"GetWindowSize", &Sakura::Lua::ImGui::GetWindowSize)
			.addFunction(/*CalcTextSize*/"CalcTextSize", &Sakura::Lua::ImGui::CalcTextSize)
		.endNamespace()

		.beginNamespace(/*Render*/"Render")
			.addFunction(/*AddRect*/"AddRect", &Sakura::Lua::ImGui::Drawings::AddRect)
			.addFunction(/*AddLine*/"AddLine", &Sakura::Lua::ImGui::Drawings::AddLine)
			.addFunction(/*AddText*/"AddText", &Sakura::Lua::ImGui::Drawings::AddText)
			.addFunction(/*AddRectFilled*/"AddRectFilled", &Sakura::Lua::ImGui::Drawings::AddRectFilled)
		.endNamespace()

		.beginNamespace(/*LocalPlayer*/"LocalPlayer")
			.addFunction(/*GetIndex*/"GetIndex", &Sakura::Lua::LocalPlayer::GetIndex)
			.addFunction(/*GetTeam*/"GetTeam", &Sakura::Lua::LocalPlayer::GetTeam)
			.addFunction(/*GetFlags*/"GetFlags", &Sakura::Lua::LocalPlayer::GetFlags)
			.addFunction(/*CheckFlag*/"CheckFlag", &Sakura::Lua::LocalPlayer::CheckFlag)
			.addFunction(/*GetButtons*/"GetButtons", &Sakura::Lua::LocalPlayer::GetButtons)
			.addFunction(/*CheckButton*/"CheckButton", &Sakura::Lua::LocalPlayer::CheckButton)
			.addFunction(/*PressButton*/"PressButton", &Sakura::Lua::LocalPlayer::PressButton)
			.addFunction(/*ReleaseButton*/"ReleaseButton", &Sakura::Lua::LocalPlayer::ReleaseButton)
			.addFunction(/*GetOrigin*/"GetOrigin", &Sakura::Lua::LocalPlayer::GetOrigin)
			.addFunction(/*GetEyePosition*/"GetEyePosition", &Sakura::Lua::LocalPlayer::GetEyePosition)
			.addFunction(/*GetVelocity*/"GetVelocity", &Sakura::Lua::LocalPlayer::GetVelocity)
			.addFunction(/*GetBaseVelocity*/"GetBaseVelocity", &Sakura::Lua::LocalPlayer::GetBaseVelocity)
			.addFunction(/*PredictOrigin*/"PredictOrigin", &Sakura::Lua::LocalPlayer::PredictOrigin)
			.addFunction(/*GetHealth*/"GetHealth", &Sakura::Lua::LocalPlayer::GetHealth)
			.addFunction(/*GetFlashPercentage*/"GetFlashPercentage", &Sakura::Lua::LocalPlayer::GetFlashPercentage)
			.addFunction(/*GetViewAngles*/"GetViewAngles", &Sakura::Lua::LocalPlayer::GetViewAngles)
			.addFunction(/*SetViewAngles*/"SetViewAngles", &Sakura::Lua::LocalPlayer::SetViewAngles)
			.addFunction(/*IsAlive*/"IsAlive", &Sakura::Lua::LocalPlayer::IsAlive)
			.addFunction(/*IsSpectator*/"IsSpectator", &Sakura::Lua::LocalPlayer::IsSpectator)
			.addFunction(/*IsScoped*/"IsScoped", &Sakura::Lua::LocalPlayer::IsScoped)
			.addFunction(/*IsInGame*/"IsInGame", &Sakura::Player::Local::InGame)
			.addFunction(/*IsFlashed*/"IsFlashed", &Sakura::Lua::LocalPlayer::IsFlashed)
			.addFunction(/*IsCurWeaponKnife*/"IsCurWeaponKnife", &Sakura::Lua::LocalPlayer::IsCurWeaponKnife)
			.addFunction(/*IsCurWeaponPistol*/"IsCurWeaponPistol", &Sakura::Lua::LocalPlayer::IsCurWeaponPistol)
			.addFunction(/*IsCurWeaponNade*/"IsCurWeaponNade", &Sakura::Lua::LocalPlayer::IsCurWeaponNade)
			.addFunction(/*IsCurWeaponSniper*/"IsCurWeaponSniper", &Sakura::Lua::LocalPlayer::IsCurWeaponSniper)
			.addFunction(/*IsCurWeaponRifle*/"IsCurWeaponRifle", &Sakura::Lua::LocalPlayer::IsCurWeaponRifle)
			.addFunction(/*IsCurWeaponShotgun*/"IsCurWeaponShotgun", &Sakura::Lua::LocalPlayer::IsCurWeaponShotgun)
			.addFunction(/*IsCurWeaponMachineGun*/"IsCurWeaponMachineGun", &Sakura::Lua::LocalPlayer::IsCurWeaponMachineGun)
			.addFunction(/*IsCurWeaponSubMachineGun*/"IsCurWeaponSubMachineGun", &Sakura::Lua::LocalPlayer::IsCurWeaponSubMachineGun)
			.addFunction(/*GetWeapon*/"GetWeapon", &GetWeapon)
			.addFunction(/*GetScreenFade*/"GetScreenFade", &Sakura::Lua::LocalPlayer::GetScreenFade)
			.addFunction(/*FixMoveStart*/"FixMoveStart", &Sakura::Lua::LocalPlayer::FixMoveStart)
			.addFunction(/*FixMoveEnd*/"FixMoveEnd", &Sakura::Lua::LocalPlayer::FixMoveEnd)
		.endNamespace()

		.beginNamespace(/*Player*/"Player")
			.addFunction(/*GetTeam*/"GetTeam", &Sakura::Lua::Player::GetTeam)
			.addFunction(/*GetOrigin*/"GetOrigin", &Sakura::Lua::Player::GetOrigin)
			.addFunction(/*GetName*/"GetName", &Sakura::Lua::Player::GetName)
			.addFunction(/*GetModelName*/"GetModelName", &Sakura::Lua::Player::GetModelName)
			.addFunction(/*GetDistance*/"GetDistance", &Sakura::Lua::Player::GetDistance)
			.addFunction(/*GetActualDistance*/"GetActualDistance", &Sakura::Lua::Player::GetActualDistance)
			.addFunction(/*GetPing*/"GetPing", &Sakura::Lua::Player::GetPing)
			.addFunction(/*GetHealth*/"GetHealth", &Sakura::Lua::Player::GetHealth)
			.addFunction(/*GetAngles*/"GetAngles", &Sakura::Lua::Player::GetAngles)
			.addFunction(/*GetVelocity*/"GetVelocity", &Sakura::Lua::Player::GetVelocity)
			.addFunction(/*GetBaseVelocity*/"GetBaseVelocity", &Sakura::Lua::Player::GetBaseVelocity)
			.addFunction(/*GetMins*/"GetMins", &Sakura::Lua::Player::GetMins)
			.addFunction(/*GetMaxs*/"GetMaxs", &Sakura::Lua::Player::GetMaxs)
			.addFunction(/*PredictOrigin*/"PredictOrigin", &Sakura::Lua::Player::PredictOrigin)
			.addFunction(/*IsAlive*/"IsAlive", &Sakura::Lua::Player::IsAlive)
			.addFunction(/*IsSpectator*/"IsSpectator", &Sakura::Lua::Player::IsSpectator)
		.endNamespace()

		.beginNamespace(/*Entity*/"Entity")
			.addFunction(/*IsValid*/"IsValid", &Sakura::Lua::Entity::IsValid)
			.addFunction(/*IsPlayer*/"IsPlayer", &Sakura::Lua::Entity::IsPlayer)
			.addFunction(/*IsSpectator*/"IsSpectator", &Sakura::Lua::Entity::IsSpectator)
			.addFunction(/*GetOrigin*/"GetOrigin", &Sakura::Lua::Entity::GetOrigin)
			.addFunction(/*GetAngles*/"GetAngles", &Sakura::Lua::Entity::GetAngles)
			.addFunction(/*GetVelocity*/"GetVelocity", &Sakura::Lua::Entity::GetVelocity)
			.addFunction(/*GetBaseVelocity*/"GetBaseVelocity", &Sakura::Lua::Entity::GetBaseVelocity)
			.addFunction(/*GetMins*/"GetMins", &Sakura::Lua::Entity::GetMins)
			.addFunction(/*GetMaxs*/"GetMaxs", &Sakura::Lua::Entity::GetMaxs)
			.addFunction(/*PredictOrigin*/"PredictOrigin", &Sakura::Lua::Entity::PredictOrigin)
			.addFunction(/*GetHealth*/"GetHealth", &Sakura::Lua::Entity::GetHealth)
			.addFunction(/*GetTeam*/"GetTeam", &Sakura::Lua::Entity::GetTeam)
			.addFunction(/*GetOwner*/"GetOwner", &Sakura::Lua::Entity::GetOwner)
			.addFunction(/*GetSequence*/"GetSequence", &Sakura::Lua::Entity::GetSequence)
			.addFunction(/*GetModelName*/"GetModelName", &Sakura::Lua::Entity::GetModelName)
		.endNamespace()

		.beginNamespace(/*Trace*/"Trace")
			.addCFunction(/*Line*/"Line", &Sakura::Lua::Trace::LineLua)
			.addCFunction(/*Visible*/"Visible", &Sakura::Lua::Trace::VisibleLua)
		.endNamespace()

				.beginNamespace("Settings")
			.addFunction("SaveInt", &Sakura::Lua::Settings::SaveInt)
			.addFunction("SaveFloat", &Sakura::Lua::Settings::SaveFloat)
			.addFunction("SaveBool", &Sakura::Lua::Settings::SaveBool)

			.addFunction("LoadInt", &Sakura::Lua::Settings::LoadInt)
			.addFunction("LoadFloat", &Sakura::Lua::Settings::LoadFloat)
			.addFunction("LoadBool", &Sakura::Lua::Settings::LoadBool)
		.endNamespace()

		.beginNamespace(/*Log*/"Log")
			.addFunction(/*File*/"File", &Sakura::Lua::Log::File)
			.addFunction(/*Console*/"Console", &Sakura::Lua::Log::Console)
		.endNamespace()

		.beginNamespace(/*Notify*/"Notify")
			.addFunction(/*Create*/"Create", &Sakura::Lua::Notify::Create)
		.endNamespace()
		;

	DefineLuaGlobal(L, /*SAKURA_MENU_RENDER*/"SAKURA_MENU_RENDER", SAKURA_CALLBACK_AT_RENDERING_MENU);
	DefineLuaGlobal(L, /*SAKURA_WINDOW_RENDER*/"SAKURA_WINDOW_RENDER", SAKURA_CALLBACK_AT_RENDERING_WINDOW);
	DefineLuaGlobal(L, /*SAKURA_BACKGROUND_RENDER*/"SAKURA_BACKGROUND_RENDER", SAKURA_CALLBACK_AT_RENDERING_BACKGROUND);
	DefineLuaGlobal(L, /*SAKURA_CLIENT_MOVE*/"SAKURA_CLIENT_MOVE", SAKURA_CALLBACK_AT_CLIENT_MOVE);
	DefineLuaGlobal(L, /*SAKURA_CLIENT_BIND*/"SAKURA_CLIENT_BIND", SAKURA_CALLBACK_AT_CLIENT_BIND);
	DefineLuaGlobal(L, /*SAKURA_DEATH_MESSAGE*/"SAKURA_DEATH_MESSAGE", SAKURA_CALLBACK_AT_DEATH_MESSAGE);
	DefineLuaGlobal(L, /*SAKURA_NEWROUND_MESSAGE*/"SAKURA_NEWROUND_MESSAGE", SAKURA_CALLBACK_AT_RESETHUD_MESSAGE);
	DefineLuaGlobal(L, /*SAKURA_SELFDAMAGE_MESSAGE*/"SAKURA_SELFDAMAGE_MESSAGE", SAKURA_CALLBACK_AT_DAMAGE_MESSAGE);
	DefineLuaGlobal(L, /*SAKURA_ADD_ENTITY*/"SAKURA_ADD_ENTITY", SAKURA_CALLBACK_AT_ADDENTITY);
	DefineLuaGlobal(L, /*SAKURA_DYNAMICSOUND_PLAY*/"SAKURA_DYNAMICSOUND_PLAY", SAKURA_CALLBACK_AT_DYNAMICSOUND);
	DefineLuaGlobal(L, /*SAKURA_SOUND_INIT*/"SAKURA_SOUND_INIT", SAKURA_CALLBACK_AT_INIT_BASS);
	//DefineLuaGlobal(L, "SAKURA_LOAD_CONFIG", SAKURA_CALLBACK_AT_LOAD_CONFIG);
	//DefineLuaGlobal(L, "SAKURA_SAVE_CONFIG", SAKURA_CALLBACK_AT_SAVE_CONFIG);

	DefineLuaGlobal(L, /*TEAM_TT*/"TEAM_TT", TEAM_TT);
	DefineLuaGlobal(L, /*TEAM_CT*/"TEAM_CT", TEAM_CT);
	
	DefineLuaGlobal(L, /*ENTITY_TYPE_NORMAL*/"ENTITY_TYPE_NORMAL", ENTITY_TYPE_NORMAL);
	DefineLuaGlobal(L, /*ENTITY_TYPE_PLAYER*/"ENTITY_TYPE_PLAYER", ENTITY_TYPE_PLAYER);

	DefineLuaGlobal(L, /*PM_NORMAL*/"PM_NORMAL", PM_NORMAL);
	DefineLuaGlobal(L, /*PM_STUDIO_IGNORE*/"PM_STUDIO_IGNORE", PM_STUDIO_IGNORE);
	DefineLuaGlobal(L, /*PM_STUDIO_BOX*/"PM_STUDIO_BOX", PM_STUDIO_BOX);
	DefineLuaGlobal(L, /*PM_GLASS_IGNORE*/"PM_GLASS_IGNORE", PM_GLASS_IGNORE);
	DefineLuaGlobal(L, /*PM_WORLD_ONLY*/"PM_WORLD_ONLY", PM_WORLD_ONLY);

	DefineLuaGlobal(L, /*CHAR_TEX_CONCRETE*/"CHAR_TEX_CONCRETE", CHAR_TEX_CONCRETE);
	DefineLuaGlobal(L, /*CHAR_TEX_METAL*/"CHAR_TEX_METAL", CHAR_TEX_METAL);
	DefineLuaGlobal(L, /*CHAR_TEX_DIRT*/"CHAR_TEX_DIRT", CHAR_TEX_DIRT);
	DefineLuaGlobal(L, /*CHAR_TEX_VENT*/"CHAR_TEX_VENT", CHAR_TEX_VENT);
	DefineLuaGlobal(L, /*CHAR_TEX_GRATE*/"CHAR_TEX_GRATE", CHAR_TEX_GRATE);
	DefineLuaGlobal(L, /*CHAR_TEX_TILE*/"CHAR_TEX_TILE", CHAR_TEX_TILE);
	DefineLuaGlobal(L, /*CHAR_TEX_SLOSH*/"CHAR_TEX_SLOSH", CHAR_TEX_SLOSH);
	DefineLuaGlobal(L, /*CHAR_TEX_WOOD*/"CHAR_TEX_WOOD", CHAR_TEX_WOOD);
	DefineLuaGlobal(L, /*CHAR_TEX_COMPUTER*/"CHAR_TEX_COMPUTER", CHAR_TEX_COMPUTER);
	DefineLuaGlobal(L, /*CHAR_TEX_GLASS*/"CHAR_TEX_GLASS", CHAR_TEX_GLASS);
	DefineLuaGlobal(L, /*CHAR_TEX_FLESH*/"CHAR_TEX_FLESH", CHAR_TEX_FLESH);
	
	DefineLuaGlobal(L, /*FL_FLY*/"FL_FLY", FL_FLY);
	DefineLuaGlobal(L, /*FL_SWIM*/"FL_SWIM", FL_SWIM);
	DefineLuaGlobal(L, /*FL_CONVEYOR*/"FL_CONVEYOR", FL_CONVEYOR);
	DefineLuaGlobal(L, /*FL_CLIENT*/"FL_CLIENT", FL_CLIENT);
	DefineLuaGlobal(L, /*FL_INWATER*/"FL_INWATER", FL_INWATER);
	DefineLuaGlobal(L, /*FL_MONSTER*/"FL_MONSTER", FL_MONSTER);
	DefineLuaGlobal(L, /*FL_GODMODE*/"FL_GODMODE", FL_GODMODE);
	DefineLuaGlobal(L, /*FL_NOTARGET*/"FL_NOTARGET", FL_NOTARGET);
	DefineLuaGlobal(L, /*FL_SKIPLOCALHOST*/"FL_SKIPLOCALHOST", FL_SKIPLOCALHOST);
	DefineLuaGlobal(L, /*FL_ONGROUND*/"FL_ONGROUND", FL_ONGROUND);
	DefineLuaGlobal(L, /*FL_PARTIALGROUND*/"FL_PARTIALGROUND", FL_PARTIALGROUND);
	DefineLuaGlobal(L, /*FL_WATERJUMP*/"FL_WATERJUMP", FL_WATERJUMP);
	DefineLuaGlobal(L, /*FL_FROZEN*/"FL_FROZEN", FL_FROZEN);
	DefineLuaGlobal(L, /*FL_FAKECLIENT*/"FL_FAKECLIENT", FL_FAKECLIENT);
	DefineLuaGlobal(L, /*FL_DUCKING*/"FL_DUCKING", FL_DUCKING);
	DefineLuaGlobal(L, /*FL_FLOAT*/"FL_FLOAT", FL_FLOAT);
	DefineLuaGlobal(L, /*FL_GRAPHED*/"FL_GRAPHED", FL_GRAPHED);
	DefineLuaGlobal(L, /*FL_IMMUNE_WATER*/"FL_IMMUNE_WATER", FL_IMMUNE_WATER);
	DefineLuaGlobal(L, /*FL_IMMUNE_SLIME*/"FL_IMMUNE_SLIME", FL_IMMUNE_SLIME);
	DefineLuaGlobal(L, /*FL_IMMUNE_LAVA*/"FL_IMMUNE_LAVA", FL_IMMUNE_LAVA);
	DefineLuaGlobal(L, /*FL_PROXY*/"FL_PROXY", FL_PROXY);
	DefineLuaGlobal(L, /*FL_ALWAYSTHINK*/"FL_ALWAYSTHINK", FL_ALWAYSTHINK);
	DefineLuaGlobal(L, /*FL_BASEVELOCITY*/"FL_BASEVELOCITY", FL_BASEVELOCITY);
	DefineLuaGlobal(L, /*FL_MONSTERCLIP*/"FL_MONSTERCLIP", FL_MONSTERCLIP);
	DefineLuaGlobal(L, /*FL_ONTRAIN*/"FL_ONTRAIN", FL_ONTRAIN);
	DefineLuaGlobal(L, /*FL_WORLDBRUSH*/"FL_WORLDBRUSH", FL_WORLDBRUSH);
	DefineLuaGlobal(L, /*FL_SPECTATOR*/"FL_SPECTATOR", FL_SPECTATOR);
	DefineLuaGlobal(L, /*FL_CUSTOMENTITY*/"FL_CUSTOMENTITY", FL_CUSTOMENTITY);
	DefineLuaGlobal(L, /*FL_KILLME*/"FL_KILLME", FL_KILLME);
	DefineLuaGlobal(L, /*FL_DORMANT*/"FL_DORMANT", FL_DORMANT);
	
	DefineLuaGlobal(L, /*K_TAB*/"K_TAB", K_TAB);
	DefineLuaGlobal(L, /*K_ENTER*/"K_ENTER", K_ENTER);
	DefineLuaGlobal(L, /*K_ESCAPE*/"K_ESCAPE", K_ESCAPE);
	DefineLuaGlobal(L, /*K_SPACE*/"K_SPACE", K_SPACE);
	DefineLuaGlobal(L, /*K_0*/"K_0", K_0);
	DefineLuaGlobal(L, /*K_1*/"K_1", K_1);
	DefineLuaGlobal(L, /*K_2*/"K_2", K_2);
	DefineLuaGlobal(L, /*K_3*/"K_3", K_3);
	DefineLuaGlobal(L, /*K_4*/"K_4", K_4);
	DefineLuaGlobal(L, /*K_5*/"K_5", K_5);
	DefineLuaGlobal(L, /*K_6*/"K_6", K_6);
	DefineLuaGlobal(L, /*K_7*/"K_7", K_7);
	DefineLuaGlobal(L, /*K_8*/"K_8", K_8);
	DefineLuaGlobal(L, /*K_9*/"K_9", K_9);
	DefineLuaGlobal(L, /*K_A*/"K_A", K_A);
	DefineLuaGlobal(L, /*K_B*/"K_B", K_B);
	DefineLuaGlobal(L, /*K_C*/"K_C", K_C);
	DefineLuaGlobal(L, /*K_D*/"K_D", K_D);
	DefineLuaGlobal(L, /*K_E*/"K_E", K_E);
	DefineLuaGlobal(L, /*K_F*/"K_F", K_F);
	DefineLuaGlobal(L, /*K_G*/"K_G", K_G);
	DefineLuaGlobal(L, /*K_H*/"K_H", K_H);
	DefineLuaGlobal(L, /*K_I*/"K_I", K_I);
	DefineLuaGlobal(L, /*K_J*/"K_J", K_J);
	DefineLuaGlobal(L, /*K_K*/"K_K", K_K);
	DefineLuaGlobal(L, /*K_L*/"K_L", K_L);
	DefineLuaGlobal(L, /*K_M*/"K_M", K_M);
	DefineLuaGlobal(L, /*K_N*/"K_N", K_N);
	DefineLuaGlobal(L, /*K_O*/"K_O", K_O);
	DefineLuaGlobal(L, /*K_P*/"K_P", K_P);
	DefineLuaGlobal(L, /*K_Q*/"K_Q", K_Q);
	DefineLuaGlobal(L, /*K_R*/"K_R", K_R);
	DefineLuaGlobal(L, /*K_S*/"K_S", K_S);
	DefineLuaGlobal(L, /*K_T*/"K_T", K_T);
	DefineLuaGlobal(L, /*K_U*/"K_U", K_U);
	DefineLuaGlobal(L, /*K_V*/"K_V", K_V);
	DefineLuaGlobal(L, /*K_W*/"K_W", K_W);
	DefineLuaGlobal(L, /*K_X*/"K_X", K_X);
	DefineLuaGlobal(L, /*K_Y*/"K_Y", K_Y);
	DefineLuaGlobal(L, /*K_Z*/"K_Z", K_Z);
	DefineLuaGlobal(L, /*K_BACKSPACE*/"K_BACKSPACE", K_BACKSPACE);
	DefineLuaGlobal(L, /*K_UPARROW*/"K_UPARROW", K_UPARROW);
	DefineLuaGlobal(L, /*K_DOWNARROW*/"K_DOWNARROW", K_DOWNARROW);
	DefineLuaGlobal(L, /*K_LEFTARROW*/"K_LEFTARROW", K_LEFTARROW);
	DefineLuaGlobal(L, /*K_RIGHTARROW*/"K_RIGHTARROW", K_RIGHTARROW);
	DefineLuaGlobal(L, /*K_ALT*/"K_ALT", K_ALT);
	DefineLuaGlobal(L, /*K_CTRL*/"K_CTRL", K_CTRL);
	DefineLuaGlobal(L, /*K_SHIFT*/"K_SHIFT", K_SHIFT);
	DefineLuaGlobal(L, /*K_F1*/"K_F1", K_F1);
	DefineLuaGlobal(L, /*K_F2*/"K_F2", K_F2);
	DefineLuaGlobal(L, /*K_F3*/"K_F3", K_F3);
	DefineLuaGlobal(L, /*K_F4*/"K_F4", K_F4);
	DefineLuaGlobal(L, /*K_F5*/"K_F5", K_F5);
	DefineLuaGlobal(L, /*K_F6*/"K_F6", K_F6);
	DefineLuaGlobal(L, /*K_F7*/"K_F7", K_F7);
	DefineLuaGlobal(L, /*K_F8*/"K_F8", K_F8);
	DefineLuaGlobal(L, /*K_F9*/"K_F9", K_F9);
	DefineLuaGlobal(L, /*K_F10*/"K_F10", K_F10);
	DefineLuaGlobal(L, /*K_F11*/"K_F11", K_F11);
	DefineLuaGlobal(L, /*K_F12*/"K_F12", K_F12);
	DefineLuaGlobal(L, /*K_INS*/"K_INS", K_INS);
	DefineLuaGlobal(L, /*K_DEL*/"K_DEL", K_DEL);
	DefineLuaGlobal(L, /*K_PGDN*/"K_PGDN", K_PGDN);
	DefineLuaGlobal(L, /*K_PGUP*/"K_PGUP", K_PGUP);
	DefineLuaGlobal(L, /*K_HOME*/"K_HOME", K_HOME);
	DefineLuaGlobal(L, /*K_END*/"K_END", K_END);
	DefineLuaGlobal(L, /*K_KP_HOME*/"K_KP_HOME", K_KP_HOME);
	DefineLuaGlobal(L, /*K_KP_UPARROW*/"K_KP_UPARROW", K_KP_UPARROW);
	DefineLuaGlobal(L, /*K_KP_PGUP*/"K_KP_PGUP", K_KP_PGUP);
	DefineLuaGlobal(L, /*K_KP_LEFTARROW*/"K_KP_LEFTARROW", K_KP_LEFTARROW);
	DefineLuaGlobal(L, /*K_KP_5*/"K_KP_5", K_KP_5);
	DefineLuaGlobal(L, /*K_KP_RIGHTARROW*/"K_KP_RIGHTARROW", K_KP_RIGHTARROW);
	DefineLuaGlobal(L, /*K_KP_END*/"K_KP_END", K_KP_END);
	DefineLuaGlobal(L, /*K_KP_DOWNARROW*/"K_KP_DOWNARROW", K_KP_DOWNARROW);
	DefineLuaGlobal(L, /*K_KP_PGDN*/"K_KP_PGDN", K_KP_PGDN);
	DefineLuaGlobal(L, /*K_KP_ENTER*/"K_KP_ENTER", K_KP_ENTER);
	DefineLuaGlobal(L, /*K_KP_INS*/"K_KP_INS", K_KP_INS);
	DefineLuaGlobal(L, /*K_KP_DEL*/"K_KP_DEL", K_KP_DEL);
	DefineLuaGlobal(L, /*K_KP_SLASH*/"K_KP_SLASH", K_KP_SLASH);
	DefineLuaGlobal(L, /*K_KP_MINUS*/"K_KP_MINUS", K_KP_MINUS);
	DefineLuaGlobal(L, /*K_KP_PLUS*/"K_KP_PLUS", K_KP_PLUS);
	DefineLuaGlobal(L, /*K_CAPSLOCK*/"K_CAPSLOCK", K_CAPSLOCK);
	DefineLuaGlobal(L, /*K_MWHEELDOWN*/"K_MWHEELDOWN", K_MWHEELDOWN);
	DefineLuaGlobal(L, /*K_MWHEELUP*/"K_MWHEELUP", K_MWHEELUP);
	DefineLuaGlobal(L, /*K_MOUSE1*/"K_MOUSE1", K_MOUSE1);
	DefineLuaGlobal(L, /*K_MOUSE2*/"K_MOUSE2", K_MOUSE2);
	DefineLuaGlobal(L, /*K_MOUSE3*/"K_MOUSE3", K_MOUSE3);
	DefineLuaGlobal(L, /*K_MOUSE4*/"K_MOUSE4", K_MOUSE4);
	DefineLuaGlobal(L, /*K_MOUSE5*/"K_MOUSE5", K_MOUSE5);
	DefineLuaGlobal(L, /*K_PAUSE*/"K_PAUSE", K_PAUSE);
	
	DefineLuaGlobal(L, /*IN_ATTACK*/"IN_ATTACK", IN_ATTACK);
	DefineLuaGlobal(L, /*IN_JUMP*/"IN_JUMP", IN_JUMP);
	DefineLuaGlobal(L, /*IN_DUCK*/"IN_DUCK", IN_DUCK);
	DefineLuaGlobal(L, /*IN_FORWARD*/"IN_FORWARD", IN_FORWARD);
	DefineLuaGlobal(L, /*IN_BACK*/"IN_BACK", IN_BACK);
	DefineLuaGlobal(L, /*IN_USE*/"IN_USE", IN_USE);
	DefineLuaGlobal(L, /*IN_CANCEL*/"IN_CANCEL", IN_CANCEL);
	DefineLuaGlobal(L, /*IN_LEFT*/"IN_LEFT", IN_LEFT);
	DefineLuaGlobal(L, /*IN_RIGHT*/"IN_RIGHT", IN_RIGHT);
	DefineLuaGlobal(L, /*IN_MOVELEFT*/"IN_MOVELEFT", IN_MOVELEFT);
	DefineLuaGlobal(L, /*IN_MOVERIGHT*/"IN_MOVERIGHT", IN_MOVERIGHT);
	DefineLuaGlobal(L, /*IN_ATTACK2*/"IN_ATTACK2", IN_ATTACK2);
	DefineLuaGlobal(L, /*IN_RUN*/"IN_RUN", IN_RUN);
	DefineLuaGlobal(L, /*IN_RELOAD*/"IN_RELOAD", IN_RELOAD);
	DefineLuaGlobal(L, /*IN_ALT1*/"IN_ALT1", IN_ALT1);
	DefineLuaGlobal(L, /*IN_SCORE*/"IN_SCORE", IN_SCORE);
	
	DefineLuaGlobal(L, /*WEAPON_NONE*/"WEAPON_NONE", WEAPON_NONE);
	DefineLuaGlobal(L, /*WEAPON_P228*/"WEAPON_P228", WEAPON_P228);
	DefineLuaGlobal(L, /*WEAPON_GLOCK*/"WEAPON_GLOCK", WEAPON_GLOCK);
	DefineLuaGlobal(L, /*WEAPON_SCOUT*/"WEAPON_SCOUT", WEAPON_SCOUT);
	DefineLuaGlobal(L, /*WEAPON_HEGRENADE*/"WEAPON_HEGRENADE", WEAPON_HEGRENADE);
	DefineLuaGlobal(L, /*WEAPON_XM1014*/"WEAPON_XM1014", WEAPON_XM1014);
	DefineLuaGlobal(L, /*WEAPON_C4*/"WEAPON_C4", WEAPON_C4);
	DefineLuaGlobal(L, /*WEAPON_MAC10*/"WEAPON_MAC10", WEAPON_MAC10);
	DefineLuaGlobal(L, /*WEAPON_AUG*/"WEAPON_AUG", WEAPON_AUG);
	DefineLuaGlobal(L, /*WEAPON_SMOKEGRENADE*/"WEAPON_SMOKEGRENADE", WEAPON_SMOKEGRENADE);
	DefineLuaGlobal(L, /*WEAPON_ELITE*/"WEAPON_ELITE", WEAPON_ELITE);
	DefineLuaGlobal(L, /*WEAPON_FIVESEVEN*/"WEAPON_FIVESEVEN", WEAPON_FIVESEVEN);
	DefineLuaGlobal(L, /*WEAPON_UMP45*/"WEAPON_UMP45", WEAPON_UMP45);
	DefineLuaGlobal(L, /*WEAPON_SG550*/"WEAPON_SG550", WEAPON_SG550);
	DefineLuaGlobal(L, /*WEAPON_GALIL*/"WEAPON_GALIL", WEAPON_GALIL);
	DefineLuaGlobal(L, /*WEAPON_FAMAS*/"WEAPON_FAMAS", WEAPON_FAMAS);
	DefineLuaGlobal(L, /*WEAPON_USP*/"WEAPON_USP", WEAPON_USP);
	DefineLuaGlobal(L, /*WEAPON_GLOCK18*/"WEAPON_GLOCK18", WEAPON_GLOCK18);
	DefineLuaGlobal(L, /*WEAPON_AWP*/"WEAPON_AWP", WEAPON_AWP);
	DefineLuaGlobal(L, /*WEAPON_MP5N*/"WEAPON_MP5N", WEAPON_MP5N);
	DefineLuaGlobal(L, /*WEAPON_M249*/"WEAPON_M249", WEAPON_M249);
	DefineLuaGlobal(L, /*WEAPON_M3*/"WEAPON_M3", WEAPON_M3);
	DefineLuaGlobal(L, /*WEAPON_M4A1*/"WEAPON_M4A1", WEAPON_M4A1);
	DefineLuaGlobal(L, /*WEAPON_TMP*/"WEAPON_TMP", WEAPON_TMP);
	DefineLuaGlobal(L, /*WEAPON_G3SG1*/"WEAPON_G3SG1", WEAPON_G3SG1);
	DefineLuaGlobal(L, /*WEAPON_FLASHBANG*/"WEAPON_FLASHBANG", WEAPON_FLASHBANG);
	DefineLuaGlobal(L, /*WEAPON_DEAGLE*/"WEAPON_DEAGLE", WEAPON_DEAGLE);
	DefineLuaGlobal(L, /*WEAPON_SG552*/"WEAPON_SG552", WEAPON_SG552);
	DefineLuaGlobal(L, /*WEAPON_AK47*/"WEAPON_AK47", WEAPON_AK47);
	DefineLuaGlobal(L, /*WEAPON_KNIFE*/"WEAPON_KNIFE", WEAPON_KNIFE);
	DefineLuaGlobal(L, /*WEAPON_P90*/"WEAPON_P90", WEAPON_P90);
	DefineLuaGlobal(L, /*WEAPON_SHIELDGUN*/"WEAPON_SHIELDGUN", WEAPON_SHIELDGUN);

	DefineLuaGlobal(L, /*ImGuiWindowFlags_None*/"ImGuiWindowFlags_None", ImGuiWindowFlags_None);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoTitleBar*/"ImGuiWindowFlags_NoTitleBar", ImGuiWindowFlags_NoTitleBar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoResize*/"ImGuiWindowFlags_NoResize", ImGuiWindowFlags_NoResize);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoMove*/"ImGuiWindowFlags_NoMove", ImGuiWindowFlags_NoMove);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoScrollbar*/"ImGuiWindowFlags_NoScrollbar", ImGuiWindowFlags_NoScrollbar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoScrollWithMouse*/"ImGuiWindowFlags_NoScrollWithMouse", ImGuiWindowFlags_NoScrollWithMouse);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoCollapse*/"ImGuiWindowFlags_NoCollapse", ImGuiWindowFlags_NoCollapse);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_AlwaysAutoResize*/"ImGuiWindowFlags_AlwaysAutoResize", ImGuiWindowFlags_AlwaysAutoResize);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoBackground*/"ImGuiWindowFlags_NoBackground", ImGuiWindowFlags_NoBackground);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoSavedSettings*/"ImGuiWindowFlags_NoSavedSettings", ImGuiWindowFlags_NoSavedSettings);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoMouseInputs*/"ImGuiWindowFlags_NoMouseInputs", ImGuiWindowFlags_NoMouseInputs);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_MenuBar*/"ImGuiWindowFlags_MenuBar", ImGuiWindowFlags_MenuBar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_HorizontalScrollbar*/"ImGuiWindowFlags_HorizontalScrollbar", ImGuiWindowFlags_HorizontalScrollbar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoFocusOnAppearing*/"ImGuiWindowFlags_NoFocusOnAppearing", ImGuiWindowFlags_NoFocusOnAppearing);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoBringToFrontOnFocus*/"ImGuiWindowFlags_NoBringToFrontOnFocus", ImGuiWindowFlags_NoBringToFrontOnFocus);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_AlwaysVerticalScrollbar*/"ImGuiWindowFlags_AlwaysVerticalScrollbar", ImGuiWindowFlags_AlwaysVerticalScrollbar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_AlwaysHorizontalScrollbar*/"ImGuiWindowFlags_AlwaysHorizontalScrollbar", ImGuiWindowFlags_AlwaysHorizontalScrollbar);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_AlwaysUseWindowPadding*/"ImGuiWindowFlags_AlwaysUseWindowPadding", ImGuiWindowFlags_AlwaysUseWindowPadding);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoNavInputs*/"ImGuiWindowFlags_NoNavInputs", ImGuiWindowFlags_NoNavInputs);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoNavFocus*/"ImGuiWindowFlags_NoNavFocus", ImGuiWindowFlags_NoNavFocus);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_UnsavedDocument*/"ImGuiWindowFlags_UnsavedDocument", ImGuiWindowFlags_UnsavedDocument);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoNav*/"ImGuiWindowFlags_NoNav", ImGuiWindowFlags_NoNav);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoDecoration*/"ImGuiWindowFlags_NoDecoration", ImGuiWindowFlags_NoDecoration);
	DefineLuaGlobal(L, /*ImGuiWindowFlags_NoInputs*/"ImGuiWindowFlags_NoInputs", ImGuiWindowFlags_NoInputs);

	return true;
}

void Sakura::Lua::Close()
{
	currentScriptIndex = 0;
	ScriptsCount = 0;

	for (auto& script : scripts)
	{
		script.RemoveAllCallbacks();
		if (script.GetState())
			lua_close(script.GetState());
	}

	scripts.clear();
}

void Sakura::Lua::Reload()
{
	Close();

	const std::string cd = Sakura::CheatDir;
	const std::string scriptExtension = /*.lua*/".lua";
	std::string scriptsLoaded;

	const std::string scriptDir = cd + /*\\scripts\\*/"\\scripts\\";

	try
	{
	for (const auto& p : std::filesystem::recursive_directory_iterator(scriptDir))
	{
		if (p.path().extension() != scriptExtension)
			continue;

		Sakura::Log::File("Loading script: %s", p.path().filename().string().c_str());

		lua_State* L = luaL_newstate();

		if (!L)
		{
			Sakura::Lua::Error(/*Error creating Lua state for script: %s*/"Error creating Lua state for script: %s", p.path().filename().string().c_str());
			continue;
		}

		luaL_openlibs(L);

		Init(L);

		if (luaL_loadfile(L, p.path().string().c_str()) != LUA_OK)
		{
			const char* error_msg = lua_tostring(L, -1);
			Sakura::Lua::Error(/*Error loading Lua script: %s*/"Error loading Lua script: %s", error_msg);
			lua_close(L);
			continue;
		}

		LuaScripts script(L, p.path().filename().string());
		scripts.push_back(std::move(script));
		LuaScripts& loadedScript = scripts.back();
		loadedScript.LoadSettings();

		// Settings.* and Hooks.Register map through the active script index while
		// the script's top-level chunk executes.
		currentScriptIndex = (int)scripts.size() - 1;

		if (lua_pcall(L, 0, 0, 0) != LUA_OK)
		{
			const char* error_msg = lua_tostring(L, -1);
			Sakura::Lua::Error(/*Error running Lua script: %s*/"Error running Lua script: %s", error_msg);
			loadedScript.RemoveAllCallbacks();
			lua_close(L);
			scripts.pop_back();
			currentScriptIndex = scripts.empty() ? 0 : (int)scripts.size() - 1;
			continue;
		}

		ScriptsCount++;

		scriptsLoaded += /* - */" - ";
		scriptsLoaded += p.path().filename().string();
		scriptsLoaded += /*\n*/"\n";
	}
	}
	catch (const std::filesystem::filesystem_error& e)
	{
		Sakura::Log::File("Filesystem error while loading scripts: %s", e.what());
	}

	currentScriptIndex = 0;

	Sakura::Log::File(/*%s (%d): \n%s*/"%s (%d): \n%s", ScriptsCount > 1 ? /*Loaded scripts*/"Loaded scripts" : /*Loaded script*/"Loaded script", ScriptsCount, scriptsLoaded.c_str());
}
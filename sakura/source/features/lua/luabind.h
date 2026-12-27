#pragma once

namespace Sakura
{
	namespace Lua
	{
		enum SAKURA_CALLBACK_TYPE
		{
			SAKURA_CALLBACK_AT_RENDERING_MENU,        // Callback function triggered during rendering of a menu
			SAKURA_CALLBACK_AT_RENDERING_WINDOW,      // Callback function triggered during rendering of a window
			SAKURA_CALLBACK_AT_RENDERING_BACKGROUND,  // Callback function triggered during rendering of a background interface
			SAKURA_CALLBACK_AT_CLIENT_MOVE,           // Callback function triggered when the client is moved
			SAKURA_CALLBACK_AT_CLIENT_BIND,           // Callback function triggered when the client is using a custom bind
			SAKURA_CALLBACK_AT_DEATH_MESSAGE,         // Callback function triggered when a death message is received
			SAKURA_CALLBACK_AT_RESETHUD_MESSAGE,      // Callback function triggered when a reset HUD message is received
			SAKURA_CALLBACK_AT_DAMAGE_MESSAGE,        // Callback function triggered when a damage message is received
			SAKURA_CALLBACK_AT_ADDENTITY,		      // Callback function triggered when an entity message is received
			SAKURA_CALLBACK_AT_INIT_BASS,             // Callback function triggered during initialization of the BASS library
			SAKURA_CALLBACK_AT_DYNAMICSOUND,          // Callback function triggered during playback of a dynamic sound
			//SAKURA_CALLBACK_AT_SAVE_CONFIG,			  // Callback function triggered when a config is saved
			//SAKURA_CALLBACK_AT_LOAD_CONFIG,			  // Callback function triggered when a config is loaded

			SAKURA_CALLBACK_ALL_CALLBACKS
		};

		struct TraceResult
		{
			Vector endpos;
			Vector normal;
			float fraction = 1.0f;
			int entity = 0;
			int hitgroup = 0;
			int textureType = 0;
			bool startsolid = false;
			bool allsolid = false;
			bool inopen = false;
			bool inwater = false;
		};

		class LuaScripts
		{
		public:
			LuaScripts(lua_State* state, std::string name) : state_(state), name_(name) {}

			void RegisterCallback(UINT id, const luabridge::LuaRef& callback) {
				callbacks_[id].push_back(callback);
			}

			void RemoveCallback(UINT id) {
				callbacks_.erase(id);
			}

			void RemoveAllCallbacks() {
				callbacks_.clear();
			}

			bool HasCallback(Sakura::Lua::SAKURA_CALLBACK_TYPE type) {
				return callbacks_.find(type) != callbacks_.end();
			}

			std::vector<luabridge::LuaRef>& GetCallbacks(UINT id) {
				return callbacks_[id];
			}

			lua_State* GetState() const {
				return state_;
			}

			std::string GetName() {
				return name_;
			}

			std::map<std::string, float>& GetSettings() {
				return settings_;
			}

			void LoadSettings();
			void SaveSettings();
		private:
			lua_State* state_;
			std::string name_;
			std::unordered_map<UINT, std::vector<luabridge::LuaRef>> callbacks_;
			std::map<std::string, float> settings_;
		};

		extern int ScriptsCount;
		extern std::vector<Sakura::Lua::LuaScripts> scripts;
		extern std::vector<HSAMPLE> Sounds;
		extern int currentScriptIndex;

		const char* CallbackName(const SAKURA_CALLBACK_TYPE type);

		template <typename... Args>
		void DispatchScript(LuaScripts& script, const SAKURA_CALLBACK_TYPE type, Args... args)
		{
			if (!script.HasCallback(type))
				return;

			// let Settings.* know which script the callback belongs to
			const int previousScriptIndex = currentScriptIndex;
			for (size_t i = 0; i < scripts.size(); ++i)
			{
				if (&scripts[i] == &script)
				{
					currentScriptIndex = (int)i;
					break;
				}
			}

			auto& callbacks = script.GetCallbacks(type);

			for (const auto& callback : callbacks)
			{
				try
				{
					callback(args...);
				}
				catch (const luabridge::LuaException& error)
				{
					if (script.GetState())
					{
						Error("Error has occurred in the lua \"%s\" script: %s", CallbackName(type), error.what());
						script.RemoveAllCallbacks();
					}

					// the callback list was cleared, the iterators are invalid
					break;
				}
			}

			currentScriptIndex = previousScriptIndex;
		}

		template <typename... Args>
		void Dispatch(const SAKURA_CALLBACK_TYPE type, Args... args)
		{
			for (auto& script : scripts)
				DispatchScript(script, type, args...);
		}

		bool Init(lua_State* L);
		void Close();
		void Reload();

		namespace Hooks
		{
			void RegisterCallBack(UINT type, luabridge::LuaRef f);
		};

		namespace Game
		{
			extern Vector vLastConvertedVector;
			bool WorldToScreen(Vector& in);
			Vector GetLastConvertedToScreenVector();

			void SendPacket(bool status);
			DWORD InitSound(const char* filename);
			void SoundPlay(const DWORD sound, const float volume);

			bool CreateVisibleEntity(const int entityType, const int entityIndexToCopy, Vector origin, const bool checkPlayerEntity = false);
			void CreateBeamPoint(Vector start, Vector end, const ImColor color = ImColor(255, 255, 255, 255), const float life = 0.1f, const float width = 1.0f, const float amplitude = 0, const float speed = 2, const int startFrame = 0, const float framerate = 0);
			int CreateBeamPointLua(lua_State* L);

			DWORD GetTime();
			float GetClientTime();

			std::string GetCommandString(const char* command);
			int GetCommandInt(const char* command);
			float GetCommandFloat(const char* command);
			void ExecuteCommand(const char* command);
		};

		namespace LocalPlayer
		{
			int GetIndex();
			int GetTeam();
			int GetFlags();
			int GetHealth();
			int GetButtons();
			int GetFlashPercentage();

			Vector GetViewAngles();
			Vector GetOrigin();
			Vector GetEyePosition();
			Vector GetVelocity();
			Vector GetBaseVelocity();
			Vector PredictOrigin(const float seconds);

			screenfade_t GetScreenFade();

			bool IsAlive();
			bool IsSpectator();
			bool IsScoped();
			bool IsFlashed();
			bool CheckFlag(const int flag);
			bool CheckButton(const usercmd_s* cmd, const int button);
			bool IsCurWeaponKnife();
			bool IsCurWeaponPistol();
			bool IsCurWeaponNade();
			bool IsCurWeaponSniper();
			bool IsCurWeaponRifle();
			bool IsCurWeaponShotgun();
			bool IsCurWeaponMachineGun();
			bool IsCurWeaponSubMachineGun();

			void PressButton(usercmd_s* cmd, const int button);
			void ReleaseButton(usercmd_s* cmd, const int button);
			void SetViewAngles(const Vector angles);
			void FixMoveStart(usercmd_s* cmd);
			void FixMoveEnd(usercmd_s* cmd);
		};

		namespace Player
		{
			int GetTeam(const int index);
			int GetHealth(const int index);
			int GetDistance(const int index);
			int GetPing(const int index);
			float GetActualDistance(const int index);
			bool IsAlive(const int index);
			bool IsSpectator(const int index);
			Vector GetOrigin(const int index);
			Vector GetAngles(const int index);
			Vector GetVelocity(const int index);
			Vector GetBaseVelocity(const int index);
			Vector GetMins(const int index);
			Vector GetMaxs(const int index);
			Vector PredictOrigin(const int index, const float seconds);
			std::string GetName(const int index);
			std::string GetModelName(const int index);
		};

		namespace Entity
		{
			bool IsValid(const int index);
			bool IsPlayer(const int index);
			bool IsSpectator(const int index);
			Vector GetOrigin(const int index);
			Vector GetAngles(const int index);
			Vector GetVelocity(const int index);
			Vector GetBaseVelocity(const int index);
			Vector GetMins(const int index);
			Vector GetMaxs(const int index);
			Vector PredictOrigin(const int index, const float seconds);
			int GetHealth(const int index);
			int GetTeam(const int index);
			int GetOwner(const int index);
			int GetSequence(const int index);
			std::string GetModelName(const int index);
		};

		namespace Trace
		{
			TraceResult Line(const Vector& start, const Vector& end, int ignoreEntity = -1, int flags = PM_GLASS_IGNORE);
			bool Visible(const Vector& start, const Vector& end, int ignoreEntity = -1, int flags = PM_GLASS_IGNORE);
			int LineLua(lua_State* L);
			int VisibleLua(lua_State* L);
		};

		namespace Log
		{
			void File(const char* text);
			void Console(const char* text);
		};

		namespace Notify
		{
			void Create(const char* szTitle, const int secondsDisplay);
		};

		namespace ImGui
		{
			void Window(const char* szTitle, ImGuiWindowFlags flags, luabridge::LuaRef lfFunction);
			void Text(const char* szText);
			bool Button(const char* szText);
			bool Checkbox(const char* szText, bool bCurrentValue);
			void SameLine();
			void Spacing();
			int Combo(const char* szText, int iCurrentValue, const char* szOptions);
			int SliderInt(const char* szText, int iTheValue, int iMinimum, int iMaximum);
			float KeyBind(const char* szText, int iKey);

			ImColor Color(const char* szText, ImColor& color);

			ImVec2 GetWindowSize();
			ImVec2 CalcTextSize(const char* label);

			namespace Drawings
			{
				void AddRect(ImVec2& start, ImVec2& end, ImColor& color, float rounding, int flags, float thickness);
				void AddLine(ImVec2& start, ImVec2& end, ImColor& color, float thickness);
				void AddText(ImVec2& position, ImColor& color, const char* szText);
				void AddRectFilled(ImVec2& start, ImVec2& end, ImColor& color, float rounding, int corners);
			};
		};

		namespace Settings
		{
			void SaveInt(const char* name, int value);
			void SaveFloat(const char* name, float value);
			void SaveBool(const char* name, bool value);

			int LoadInt(const char* name, const int value);
			float LoadFloat(const char* name, const float value);
			bool LoadBool(const char* name, const bool value);
		};

		namespace DynamicSound
		{
			void ChangeNextSoundVolume(float volume);
		};
	};
};
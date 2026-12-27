#include "client.h"
#include <Shlwapi.h>

bool Sakura::Unloading = false;
char Sakura::CheatDir[MAX_PATH];
char Sakura::HLDir[MAX_PATH];
HINSTANCE Sakura::Module;

void Sakura::Unload()
{
	bShowMenu = false;

	// the menu deactivates the game mouse while it is open; hand it back
	if (ImGui::GetCurrentContext())
		ImGui::GetIO().MouseDrawCursor = false;

	if (g_Client.IN_ActivateMouse)
		g_Client.IN_ActivateMouse();

	Sakura::Log::File("Sakura has been unloaded");

	if (g_pStudio)
		*g_pStudio = g_Studio;

	if (g_pClient)
		*g_pClient = g_Client;

	if (g_pEngine)
		*g_pEngine = g_Engine;

	if (g_pInterface)
		*g_pInterface = g_Interface;

	if (g_pStudioModelRenderer)
	{
		c_Offset.EnablePageWrite((DWORD)g_pStudioModelRenderer, sizeof(StudioModelRenderer_t));
		*g_pStudioModelRenderer = g_StudioModelRenderer;
		c_Offset.RestorePageProtection((DWORD)g_pStudioModelRenderer, sizeof(StudioModelRenderer_t));
	}

	Sakura::Hooks::RestoreAll();

	Sakura::Preview3D::Shutdown();
	Sakura::Sound::Free();
	Sakura::Lua::Close();

	if (!bOldOpenGL)
		ImGui_ImplOpenGL3_Shutdown();
	else
		ImGui_ImplOpenGL2_Shutdown();

	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	if (hGameWndProc)
		SetWindowLong(hGameWnd, GWL_WNDPROC, (LRESULT)(hGameWndProc));

	FreeLibraryAndExitThread(Sakura::Module, 0);
}

static bool g_TablesBackedUp = false;

static void RestoreGameTables()
{
	if (!g_TablesBackedUp)
		return;

	if (g_pStudio)
		*g_pStudio = g_Studio;

	if (g_pClient)
		*g_pClient = g_Client;

	if (g_pEngine)
		*g_pEngine = g_Engine;

	if (g_pInterface)
		*g_pInterface = g_Interface;

	if (g_pStudioModelRenderer)
	{
		c_Offset.EnablePageWrite((DWORD)g_pStudioModelRenderer, sizeof(StudioModelRenderer_t));
		*g_pStudioModelRenderer = g_StudioModelRenderer;
		c_Offset.RestorePageProtection((DWORD)g_pStudioModelRenderer, sizeof(StudioModelRenderer_t));
	}

	g_TablesBackedUp = false;
}

static void AbortLoad(const char* reason)
{
	Sakura::Log::File("Sakura load aborted: %s", reason ? reason : "unknown");
	c_Offset.LogDiagnosticsSummary();
	Sakura::Hooks::RestoreAll();
	RestoreGameTables();
	FreeLibraryAndExitThread(Sakura::Module, 0);
}

DWORD WINAPI Load()
{
	srand(static_cast<unsigned int>(time(NULL)));

	Sakura::File::Init();

	int moduleWaitAttempts = 0;
	while (!c_Offset.GetRendererInfo())
	{
		if (++moduleWaitAttempts >= 100)
		{
			const char* detail = c_Offset.RendererError.empty() ? "Required game modules were not found" : c_Offset.RendererError.c_str();
			c_Offset.ReportFailure("GetRendererInfo", "env", detail);
			AbortLoad("required game modules not found");
		}
		Sleep(100);
	}

	const char* rendererName = c_Offset.HLType == RENDERTYPE_HARDWARE ? "hardware" :
		c_Offset.HLType == RENDERTYPE_SOFTWARE ? "software" :
		c_Offset.HLType == RENDERTYPE_D3D ? "d3d" : "undefined";

	Sakura::Log::File("Sakura load starting (renderer=%s, hw=0x%08X/0x%X, client=0x%08X/0x%X, hl=0x%08X/0x%X)",
		rendererName, c_Offset.HwBase, c_Offset.HwSize, c_Offset.ClBase, c_Offset.ClSize, c_Offset.HlBase, c_Offset.HlSize);

	g_pClient = (cl_clientfunc_t*)c_Offset.ClientFuncs();
	if (!g_pClient)
		AbortLoad("ClientFuncs");

	g_pEngine = (cl_enginefunc_t*)c_Offset.EngineFuncs();
	if (!g_pEngine)
		AbortLoad("EngineFuncs");

	g_pStudio = (engine_studio_api_t*)c_Offset.StudioFuncs();
	if (!g_pStudio)
		AbortLoad("StudioFuncs");

	if (!g_pStudio->IsHardware || g_pStudio->IsHardware() != 1)
	{
		c_Offset.ReportFailure("OpenGL", "env", "Please run game in OpenGL renderer mode");
		AbortLoad("OpenGL");
	}

	if (!g_pClient->HUD_GetStudioModelInterface)
	{
		c_Offset.ReportFailure("FindInterface", "client", "cl_clientfunc_t::HUD_GetStudioModelInterface is null");
		AbortLoad("FindInterface");
	}

	g_pInterface = (r_studio_interface_t*)c_Offset.FindInterface((DWORD)g_pClient->HUD_GetStudioModelInterface);
	if (!g_pInterface)
		AbortLoad("FindInterface");

	if (!g_pInterface->StudioDrawModel)
	{
		c_Offset.ReportFailure("FindStudioModelRenderer", "client", "r_studio_interface_t::StudioDrawModel is null");
		AbortLoad("FindStudioModelRenderer");
	}

	g_pStudioModelRenderer = (StudioModelRenderer_t*)c_Offset.FindStudioModelRenderer((DWORD)g_pInterface->StudioDrawModel);
	if (!g_pStudioModelRenderer)
		AbortLoad("FindStudioModelRenderer");

	g_pSCR_UpdateScreen = (decltype(g_pSCR_UpdateScreen))c_Offset.FindUpdateScreen();
	if (!g_pSCR_UpdateScreen)
		AbortLoad("FindUpdateScreen");

	PreS_DynamicSound_s = (decltype(PreS_DynamicSound_s))c_Offset.PreS_DynamicSound();
	if (!PreS_DynamicSound_s)
		AbortLoad("PreS_DynamicSound");

	CL_Move_s = (decltype(CL_Move_s))c_Offset.CL_Move();
	if (!CL_Move_s)
		AbortLoad("CL_Move");

	Netchan_TransmitBits_s = (decltype(Netchan_TransmitBits_s))c_Offset.FindNetchanTransmit();
	if (!Netchan_TransmitBits_s)
		AbortLoad("FindNetchanTransmit");

	Snapshot_s = (decltype(Snapshot_s))c_Offset.FindSnapshot();
	if (!Snapshot_s)
		AbortLoad("FindSnapshot");

	Screenshot_s = (decltype(Screenshot_s))c_Offset.FindScreenshot();
	if (!Screenshot_s)
		AbortLoad("FindScreenshot");

	if (!c_Offset.GlobalTime())
		AbortLoad("GlobalTime");

	c_Offset.dwSpeedPointer = (DWORD)c_Offset.FindSpeed();
	if (!c_Offset.dwSpeedPointer)
		AbortLoad("FindSpeed");

	// Snapshot original client/engine tables before swapping callbacks
	RtlCopyMemory(&g_Client, g_pClient, sizeof(cl_clientfunc_t));
	if (!g_Client.V_CalcRefdef)
	{
		c_Offset.ReportFailure("ClientFuncs", "client", "cl_clientfunc_t::V_CalcRefdef is null after copy");
		AbortLoad("client function table validation");
	}

	RtlCopyMemory(&g_Engine, g_pEngine, sizeof(cl_enginefunc_t));
	if (!g_Engine.V_CalcShake)
	{
		c_Offset.ReportFailure("EngineFuncs", "hw", "cl_enginefunc_t::V_CalcShake is null after copy");
		AbortLoad("engine function table validation");
	}

	RtlCopyMemory(&g_Studio, g_pStudio, sizeof(engine_studio_api_t));
	if (!g_Studio.StudioSetupSkin)
	{
		c_Offset.ReportFailure("StudioFuncs", "client", "engine_studio_api_t::StudioSetupSkin is null after copy");
		AbortLoad("studio function table validation");
	}

	RtlCopyMemory(&g_Interface, g_pInterface, sizeof(r_studio_interface_t));
	if (!g_Interface.StudioDrawModel)
	{
		c_Offset.ReportFailure("FindInterface", "client", "r_studio_interface_t::StudioDrawModel is null after copy");
		AbortLoad("studio interface table validation");
	}

	RtlCopyMemory(&g_StudioModelRenderer, g_pStudioModelRenderer, sizeof(StudioModelRenderer_t));
	if (!g_StudioModelRenderer.StudioSlerpBones)
	{
		c_Offset.ReportFailure("FindStudioModelRenderer", "client", "StudioModelRenderer_t::StudioSlerpBones is null after copy");
		AbortLoad("studio model renderer table validation");
	}

	g_TablesBackedUp = true;

	pmove = (playermove_t*)c_Offset.FindPlayerMove();
	if (!pmove)
		AbortLoad("FindPlayerMove");

	client_state = (client_state_t*)c_Offset.FindClientState();
	if (!client_state)
		AbortLoad("FindClientState");

	Sakura::Message::User::Base = c_Offset.FindUserMsgBase();
	if (!Sakura::Message::User::Base)
		AbortLoad("FindUserMsgBase");

	uintptr_t steamCallPtr = 0;
	if (c_Offset.HLType != RENDERTYPE_UNDEFINED)
	{
		steamCallPtr = c_Offset.Steam_GSInitiateGameConnection();

		if (!steamCallPtr || c_Offset.FarProc((DWORD)steamCallPtr, c_Offset.HwBase, c_Offset.HwEnd))
		{
			Sakura::Log::File("Steam_GSInitiateGameConnection hook skipped (signature unavailable)");
			steamCallPtr = 0;
		}
	}

	Sakura::Hooks::Attach(&(PVOID&)g_pSCR_UpdateScreen, SCR_UpdateScreen, "SCR_UpdateScreen");
	Sakura::Hooks::Attach(&(PVOID&)PreS_DynamicSound_s, Sakura::Esp::DynamicSound, "PreS_DynamicSound");
	Sakura::Hooks::Attach(&(PVOID&)CL_Move_s, CL_Move, "CL_Move");
	Sakura::Hooks::Attach(&(PVOID&)Netchan_TransmitBits_s, Netchan_TransmitBits, "Netchan_TransmitBits");
	Sakura::Hooks::Attach(&(PVOID&)Snapshot_s, Sakura::ScreenShot::Snapshot, "Snapshot");
	Sakura::Hooks::Attach(&(PVOID&)Screenshot_s, Sakura::ScreenShot::Screenshot, "Screenshot");

	if (!BulletTrace::Hook())
		Sakura::Log::File("[bullet] EV_HLDM_FireBullets unavailable; using fallback local trace");

	c_Offset.PatchInterpolation();

	if (steamCallPtr)
	{
		g_pfnSteam_GSInitiateGameConnection = (decltype(g_pfnSteam_GSInitiateGameConnection))GetDestination(steamCallPtr);

		// patch the relative call displacement at steamCallPtr + 1
		intptr_t relative = (intptr_t)&Steam_GSInitiateGameConnection_Hooked - (intptr_t)(steamCallPtr + 5);

		Sakura::Hooks::Patch((void*)(steamCallPtr + 1), &relative, sizeof(relative), "Steam_GSInitiateGameConnection");
	}

	Sakura::Config::GetDefault();

	Sakura::Config::GetAll();

	LoadCvar();

	HookClientFunctions();

	HookStudioFunctions();

	HookStudioModelRendererFunctions();

	Sakura::LocalModel::Initialize();
	Sakura::NetExploits::Initialize();

	Sakura::Message::User::Hook();
	if (c_Offset.HasCriticalFailures())
		AbortLoad("user message hooks");

	Sakura::Hands::InitTextures();

	Sakura::Hitboxes::InitPlayerModels();

	if (!Sakura::OpenGL::Hook())
		AbortLoad("OpenGL");

	Sakura::Lua::Reload();

	Sakura::Sound::Init();

	Sakura::Log::File("Sakura initialized successfully (scripts: %i)", Sakura::Lua::ScriptsCount);

	while (true)
	{
		if (Sakura::Unloading)
		{
			Sakura::Unloading = false;
			Sakura::Unload();
			break;
		}

		Sleep(100);
	}

	return NULL;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD dwReason, LPVOID)
{
	if (dwReason == DLL_PROCESS_ATTACH)
	{
		if (GetLastError() != ERROR_ALREADY_EXISTS)
		{
			DisableThreadLibraryCalls(hinstDLL);

			Sakura::Module = hinstDLL;

			GetModuleFileName(hinstDLL, Sakura::CheatDir, 255);
			PathRemoveFileSpec(Sakura::CheatDir);
			strcat_s(Sakura::CheatDir, "\\");

			GetModuleFileName(GetModuleHandle(NULL), Sakura::HLDir, 255);
			PathRemoveFileSpec(Sakura::HLDir);
			strcat_s(Sakura::HLDir, "\\");

			CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)Load, NULL, NULL, NULL);
		}
	}

	return TRUE;
}
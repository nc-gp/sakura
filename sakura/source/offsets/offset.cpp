#include "../client.h"
#include "pattern_scan.h"

using Sakura::PatternScan::FindPattern;

AutoOffset c_Offset;

// thanks for bloodsharp
#ifndef offsetof
#define offsetof(st, m) ((size_t)&(((st *)0)->m))
#endif

#define CompareMemory(Buff1, Buff2, Size) __comparemem((const UCHAR *)Buff1, (const UCHAR *)Buff2, (UINT)Size)
#define FindMemoryClone(Start, End, Clone, Size) __findmemoryclone((const ULONG)Start, (const ULONG)End, (const ULONG)Clone, (UINT)Size)
#define FindReference(Start, End, Address) __findreference((const ULONG)Start, (const ULONG)End, (const ULONG)Address)

typedef void* Pointer;
typedef void** PPointer;
typedef unsigned Cardinal;
typedef unsigned* PCardinal;
typedef unsigned** PPCardinal;
typedef int** PPLongint;

// Layout definitions for the hardcoded displacement/opcode slots used to resolve
// engine tables. Different CS 1.6 builds shift these instruction operands.
// Validated build profile:
//   Steam CS 1.6 PatchVersion 1.1.2.7
//   hw.dll     timestamp 0x5F3D8DCC checksum 0x00191EDD
//   client.dll timestamp 0x5F28CDE0 checksum 0x00117869
//   hl.exe     timestamp 0x5F28CD59 checksum 0x0001C2CB
// The candidate marked [1.1.2.7] is the one accepted on that build.
namespace OffsetLayout
{
	struct PointerLayout
	{
		DWORD offset;
		const char* name;
		bool legacyGlobal; // accept pointers in hw.dll or hl.exe instead of client.dll
	};

	constexpr DWORD kClientFuncsScreenFadeReferenceDelta = 0x13;

	static const PointerLayout kEngineFuncsLayouts[] = {
		{ 0x22, "Initialize+0x22 (legacy hw/hl)", true },
		{ 0x1C, "Initialize+0x1C (new-patch client)", false },
		{ 0x1D, "Initialize+0x1D (steam client) [1.1.2.7]", false },
		{ 0x37, "Initialize+0x37 (hl-steam client)", false },
	};

	static const PointerLayout kStudioFuncsLayouts[] = {
		{ 0x30, "HUD_GetStudioModelInterface+0x30 (legacy hw/hl)", true },
		{ 0x1A, "HUD_GetStudioModelInterface+0x1A (new-patch/steam client) [1.1.2.7]", false },
	};

	constexpr DWORD kStudioModelRendererSlot = 0x05;
	constexpr DWORD kFindInterfaceSearchWindow = 0x50;
	constexpr UINT kFindInterfacePatternSize = 6;
	constexpr INT kFindInterfaceResultOffset = 7;
	constexpr DWORD kUserMsgSearchWindow = 0x32;
	constexpr DWORD kUserMsgCallDisplacement = 3;
	constexpr DWORD kUserMsgListDisplacement = 7;
	constexpr DWORD kClientStateCommandsDisplacement = 0x3;
	constexpr DWORD kClMoveStartDelta = 0x12;
	constexpr DWORD kClMoveResultOffset = 0x2;
	constexpr DWORD kNetchanReferenceDelta = 0x5B;
	constexpr DWORD kSpeedReferenceDelta = 0x7;
	constexpr DWORD kPlayerMoveReferenceDelta = 0x18;
	constexpr DWORD kPreS_DynamicSoundDeltaA = 0x10;
	constexpr DWORD kPreS_DynamicSoundDeltaB = 0x11;
	constexpr DWORD kSkyTextureDeltaA = 0x26;
	constexpr DWORD kSkyTextureDeltaB = 0x27;
	constexpr DWORD kScreenshotPushDelta = 0x45;
	constexpr DWORD kSnapshotPushDelta = 0x46;
	constexpr DWORD kInterpolationPatchDelta = 0x18;
	constexpr DWORD kInterpolationForcedUpSearchBack = 0x9;
	constexpr DWORD kInterpolationForcedDownDelta = 0x5;
}

namespace
{
	std::string BytesToHex(const char* data, const size_t len)
	{
		if (!data || len == 0)
			return {};

		std::string out;
		char buf[4];

		for (size_t i = 0; i < len; ++i)
		{
			snprintf(buf, sizeof(buf), "%02X", (unsigned char)data[i]);
			if (i)
				out += ' ';
			out += buf;
		}
		return out;
	}

	std::string ModulePathFromBase(const DWORD base)
	{
		char path[MAX_PATH] = {};
		if (base && GetModuleFileNameA((HMODULE)base, path, MAX_PATH))
			return path;
		return {};
	}

	void ReadModuleBuildInfo(const DWORD base, DWORD& timestamp, DWORD& checksum)
	{
		timestamp = 0;
		checksum = 0;

		if (!base)
			return;

		auto dos = (PIMAGE_DOS_HEADER)base;
		if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x10000)
			return;

		auto nt = (PIMAGE_NT_HEADERS)(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE)
			return;

		timestamp = nt->FileHeader.TimeDateStamp;
		checksum = nt->OptionalHeader.CheckSum;
	}
}

std::string AutoOffset::ResolveModuleInfo(const char* moduleKey, DWORD& base, DWORD& size)
{
	base = 0;
	size = 0;
	const std::string key = moduleKey ? moduleKey : "";

	if (key == "hw") { base = HwBase; size = HwSize; }
	else if (key == "client") { base = ClBase; size = ClSize; }
	else if (key == "gameui") { base = UiBase; size = UiSize; }
	else if (key == "hl") { base = HlBase; size = HlSize; }

	const std::string path = ModulePathFromBase(base);
	if (!path.empty())
		return path;
	return key.empty() ? std::string("<unknown>") : key;
}

void AutoOffset::ReportFailure(const char* name, const char* moduleKey, const char* detail, const char* pattern, const char* mask, bool critical)
{
	OffsetDiagnostic diag;
	diag.name = name ? name : "(unknown)";
	diag.detail = detail ? detail : "";
	diag.critical = critical;
	diag.module = ResolveModuleInfo(moduleKey, diag.moduleBase, diag.moduleSize);
	ReadModuleBuildInfo(diag.moduleBase, diag.moduleTimestamp, diag.moduleChecksum);

	if (pattern && pattern[0])
		diag.pattern = BytesToHex(pattern, strlen(pattern));
	if (mask && mask[0])
		diag.mask = mask;

	Diagnostics.push_back(diag);

	Sakura::Log::File("[offset] %s %s: %s | module=%s base=0x%08X size=0x%X timestamp=0x%08X checksum=0x%08X",
		critical ? "FAIL" : "WARN", diag.name.c_str(), diag.detail.c_str(), diag.module.c_str(),
		diag.moduleBase, diag.moduleSize, diag.moduleTimestamp, diag.moduleChecksum);

	if (!diag.pattern.empty() || !diag.mask.empty())
		Sakura::Log::File("[offset]   name=%s pattern=[%s] mask=[%s]", diag.name.c_str(), diag.pattern.c_str(), diag.mask.c_str());
}

bool AutoOffset::HasCriticalFailures() const
{
	for (const OffsetDiagnostic& diag : Diagnostics)
	{
		if (diag.critical)
			return true;
	}
	return false;
}

bool AutoOffset::IsValidModulePointer(const DWORD address) const
{
	if (!address)
		return false;

	if (!FarProc(address, HwBase, HwEnd))
		return true;
	if (!FarProc(address, ClBase, ClEnd))
		return true;
	if (HlBase && !FarProc(address, HlBase, HlEnd))
		return true;
	if (UiBase && !FarProc(address, UiBase, UiEnd))
		return true;
	return false;
}

void AutoOffset::LogDiagnosticsSummary()
{
	int critical = 0;
	int nonCritical = 0;

	for (const OffsetDiagnostic& diag : Diagnostics)
	{
		if (diag.critical)
			critical++;
		else
			nonCritical++;
	}

	Sakura::Log::File("[offset] summary: %d critical, %d non-critical", critical, nonCritical);

	const char* renderer = HLType == RENDERTYPE_HARDWARE ? "hardware" :
		HLType == RENDERTYPE_SOFTWARE ? "software" :
		HLType == RENDERTYPE_D3D ? "d3d" : "undefined";

	Sakura::Log::File("[env] renderer=%s hw=%s base=0x%08X size=0x%X client=%s base=0x%08X size=0x%X hl=%s base=0x%08X size=0x%X gameui=%s base=0x%08X size=0x%X",
		renderer,
		ModulePathFromBase(HwBase).c_str(), HwBase, HwSize,
		ModulePathFromBase(ClBase).c_str(), ClBase, ClSize,
		ModulePathFromBase(HlBase).c_str(), HlBase, HlSize,
		ModulePathFromBase(UiBase).c_str(), UiBase, UiSize);
}

bool AutoOffset::GetRendererInfo()
{
	RendererError.clear();

	DWORD GameUI = (DWORD)GetModuleHandle("GameUI.dll");
	DWORD vgui = (DWORD)GetModuleHandle("vgui.dll");
	DWORD vgui2 = (DWORD)GetModuleHandle("vgui2.dll");
	DWORD d3dim = (DWORD)GetModuleHandle("d3dim.dll");

	HwBase = (DWORD)GetModuleHandle("hw.dll"); // Hardware

	if (HwBase == NULL)
	{
		HwBase = (DWORD)GetModuleHandle("sw.dll"); // Software
		if (HwBase == NULL)
		{
			HwBase = (DWORD)GetModuleHandle(NULL); // Non-Steam?
			if (HwBase == NULL)
			{
				RendererError = "Invalid module handle: hw.dll, sw.dll and hl.exe are all missing";
				return false;
			}
			HLType = RENDERTYPE_UNDEFINED;
		}
		else
			HLType = RENDERTYPE_SOFTWARE;
	}
	else
	{
		if (d3dim == NULL)
			HLType = RENDERTYPE_HARDWARE;
		else
			HLType = RENDERTYPE_D3D;
	}

	HwSize = GetModuleSize(HwBase);

	if (HwSize == 0)
	{
		switch (HLType)
		{
		case RENDERTYPE_HARDWARE: HwSize = 0x122A000; break;
		case RENDERTYPE_UNDEFINED: HwSize = 0x2116000; break;
		case RENDERTYPE_SOFTWARE: HwSize = 0xB53000; break;
		default:
			RendererError = "Unsupported renderer type or unknown module size";
			return false;
		}
	}

	HwEnd = HwBase + HwSize - 1;

	ClBase = (DWORD)GetModuleHandle("client.dll");

	if (ClBase != NULL)
	{
		ClSize = GetModuleSize(ClBase);
		ClEnd = ClBase + ClSize - 1;
	}
	else
	{
		ClBase = HwBase;
		ClEnd = HwEnd;
		ClSize = HwSize;
	}

	if (GameUI != NULL)
	{
		UiBase = GameUI;
		UiSize = GetModuleSize(UiBase);
		UiEnd = UiBase + UiSize - 1;
	}
	else
	{
		UiBase = 0;
		UiSize = 0;
		UiEnd = 0;
	}

	HlBase = (DWORD)GetModuleHandle(NULL);
	HlSize = HlBase ? GetModuleSize(HlBase) : 0;
	HlEnd = HlBase + (HlSize ? HlSize - 1 : 0);

	std::string missing;
	if (!HwBase) missing += "hw.dll/sw.dll/hl.exe ";
	if (!ClBase) missing += "client.dll ";
	if (!GameUI) missing += "GameUI.dll ";
	if (!vgui) missing += "vgui.dll ";
	if (!vgui2) missing += "vgui2.dll ";
	if (!HlBase) missing += "hl.exe ";

	if (!missing.empty())
	{
		RendererError = "Missing required module(s): " + missing;
		return false;
	}

	return true;
}

unsigned AutoOffset::Absolute(DWORD Addr)
{
	return Sakura::PatternScan::Absolute(Addr);
}

DWORD AutoOffset::GetModuleSize(const DWORD Address)
{
	if (!Address)
		return 0;

	auto dos = (PIMAGE_DOS_HEADER)Address;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x10000)
		return 0;

	auto nt = (PIMAGE_NT_HEADERS)(Address + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE)
		return 0;

	return nt->OptionalHeader.SizeOfImage;
}

DWORD AutoOffset::FarProc(const DWORD Address, DWORD LB, DWORD HB) const
{
	return ((Address < LB) || (Address > HB));
}

BOOL AutoOffset::__comparemem(const UCHAR *buff1, const UCHAR *buff2, UINT size)
{
	return (Sakura::PatternScan::CompareMemory)(buff1, buff2, size);
}

ULONG AutoOffset::__findmemoryclone(const ULONG start, const ULONG end, const ULONG clone, UINT size)
{
	return (Sakura::PatternScan::FindMemoryClone)(start, end, clone, size);
}

ULONG AutoOffset::__findreference(const ULONG start, const ULONG end, const ULONG address)
{
	return (Sakura::PatternScan::FindReference)(start, end, address);
}

bool AutoOffset::EnablePageWrite(DWORD addr, DWORD size)
{
	return VirtualProtect((void*)addr, size, PAGE_EXECUTE_READWRITE, &dwOldPageProtection) != 0;
}

bool AutoOffset::RestorePageProtection(DWORD addr, DWORD size)
{
	bool ret = VirtualProtect((void*)addr, size, dwOldPageProtection, &dwOldPageProtection) != 0;
	FlushInstructionCache(GetCurrentProcess(), (void*)addr, size);
	return ret;
}

// FindPattern helpers moved to pattern_scan.cpp so they can be unit-tested
// without linking the client/runtime globals.

DWORD FindPush(DWORD start, DWORD end, PCHAR Message)
{
	char bPushAddrPattern[] = { 0x68 , 0x00 , 0x00 , 0x00 , 0x00 , 0x00 };
	DWORD Address = FindPattern(Message, start, end, 0);

	if (Address < start || Address > end)
		return 0;

	*(PDWORD)& bPushAddrPattern[1] = Address;
	Address = FindPattern((PCHAR)bPushAddrPattern, start, end, 0);

	if (Address < start || Address > end)
		return 0;

	return Address;
}

BOOL bCompareMemory(LPBYTE bAddress, LPBYTE bCode, UINT uSize, BOOL bPattern)
{
	UINT i;
	for (i = 0; i < uSize; i++, bCode++, bAddress++) {
		if ((*bAddress != *bCode) && (!bPattern || *bCode != 0xFF))
			return FALSE;
	}
	return TRUE;
}

PVOID AutoOffset::ClientFuncs()
{
	DWORD Old = NULL;
	PCHAR String = "ScreenFade";
	DWORD Address = (DWORD)FindMemoryClone(HwBase, HwEnd, String, 11);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("ClientFuncs", "hw", "String 'ScreenFade' not found");
		return nullptr;
	}

	const DWORD pointerSlot = OffsetLayout::kClientFuncsScreenFadeReferenceDelta;
	DWORD Reference = FindReference(HwBase, HwEnd, Address);

	if (FarProc(Reference, HwBase, HwEnd) || FarProc(Reference + pointerSlot, HwBase, HwEnd))
	{
		ReportFailure("ClientFuncs", "hw", "Reference to 'ScreenFade' not found");
		return nullptr;
	}

	PVOID ClientPtr = (PVOID)*(PDWORD)(Reference + pointerSlot); // all patch

	if (FarProc((DWORD)ClientPtr, HwBase, HwEnd))
	{
		ReportFailure("ClientFuncs", "hw", "Invalid cl_clientfunc_t pointer resolved from 'ScreenFade' reference");
		return nullptr;
	}

	Sakura::Log::File("[offset] ClientFuncs layout: ScreenFade reference +0x%X -> 0x%08X", pointerSlot, (DWORD)ClientPtr);

	VirtualProtect(ClientPtr, sizeof(double), PAGE_READWRITE, &Old);

	return ClientPtr;
}

PVOID AutoOffset::EngineFuncs()
{
	DWORD Old = NULL;

	if (!g_pClient || !g_pClient->Initialize)
	{
		ReportFailure("EngineFuncs", "client", "cl_clientfunc_t::Initialize is null");
		return nullptr;
	}

	if (!IsValidModulePointer((DWORD)g_pClient->Initialize))
	{
		ReportFailure("EngineFuncs", "client", "cl_clientfunc_t::Initialize points outside loaded game modules");
		return nullptr;
	}

	PVOID EnginePtr = nullptr;
	const char* selectedLayout = nullptr;

	for (const OffsetLayout::PointerLayout& layout : OffsetLayout::kEngineFuncsLayouts)
	{
		const DWORD candidate = *(DWORD*)((DWORD)g_pClient->Initialize + layout.offset);
		const bool valid = layout.legacyGlobal
			? (!FarProc(candidate, HwBase, HwEnd) || (HlBase && !FarProc(candidate, HlBase, HlEnd)))
			: !FarProc(candidate, ClBase, ClEnd);

		if (valid)
		{
			EnginePtr = (PVOID)candidate;
			selectedLayout = layout.name;
			break;
		}
	}

	if (!EnginePtr)
	{
		ReportFailure("EngineFuncs", "client", "Could not resolve cl_enginefunc_t pointer from Initialize (tried +0x22/+0x1C/+0x1D/+0x37)");
		return nullptr;
	}

	Sakura::Log::File("[offset] EngineFuncs layout: %s -> 0x%08X", selectedLayout, (DWORD)EnginePtr);

	VirtualProtect(EnginePtr, sizeof(double), PAGE_READWRITE, &Old);

	return EnginePtr;
}

PVOID AutoOffset::StudioFuncs()
{
	DWORD Old = NULL;

	if (!g_pClient || !g_pClient->HUD_GetStudioModelInterface)
	{
		ReportFailure("StudioFuncs", "client", "cl_clientfunc_t::HUD_GetStudioModelInterface is null");
		return nullptr;
	}

	if (!IsValidModulePointer((DWORD)g_pClient->HUD_GetStudioModelInterface))
	{
		ReportFailure("StudioFuncs", "client", "cl_clientfunc_t::HUD_GetStudioModelInterface points outside loaded game modules");
		return nullptr;
	}

	PVOID StudioPtr = nullptr;
	const char* selectedLayout = nullptr;

	for (const OffsetLayout::PointerLayout& layout : OffsetLayout::kStudioFuncsLayouts)
	{
		const DWORD candidate = *(DWORD*)((DWORD)g_pClient->HUD_GetStudioModelInterface + layout.offset);
		const bool valid = layout.legacyGlobal
			? (!FarProc(candidate, HwBase, HwEnd) || (HlBase && !FarProc(candidate, HlBase, HlEnd)))
			: !FarProc(candidate, ClBase, ClEnd);

		if (valid)
		{
			StudioPtr = (PVOID)candidate;
			selectedLayout = layout.name;
			break;
		}
	}

	if (!StudioPtr)
	{
		ReportFailure("StudioFuncs", "client", "Could not resolve engine_studio_api_t pointer from HUD_GetStudioModelInterface (tried +0x30/+0x1A)");
		return nullptr;
	}

	Sakura::Log::File("[offset] StudioFuncs layout: %s -> 0x%08X", selectedLayout, (DWORD)StudioPtr);

	VirtualProtect(StudioPtr, sizeof(double), PAGE_READWRITE, &Old);

	return StudioPtr;
}

PUserMsg AutoOffset::FindUserMsgBase()
{
	if (!g_Engine.pfnHookUserMsg)
	{
		ReportFailure("FindUserMsgBase", "hw", "g_Engine.pfnHookUserMsg is null");
		return nullptr;
	}

	DWORD Address = (DWORD)g_Engine.pfnHookUserMsg;
	PCHAR pattern1 = "\x52\x50\xE8\xFF\xFF\xFF\xFF\x83";
	PCHAR mask1 = "xxx????x";

	DWORD raw = FindPattern(pattern1, mask1, Address, Address + OffsetLayout::kUserMsgSearchWindow, OffsetLayout::kUserMsgCallDisplacement);

	if (FarProc(raw, HwBase, HwEnd))
	{
		ReportFailure("FindUserMsgBase", "hw", "First user-message signature not found near pfnHookUserMsg", pattern1, mask1);
		return nullptr;
	}

	DWORD UserMsgBase = Absolute(raw);

	if (FarProc(UserMsgBase, HwBase, HwEnd))
	{
		ReportFailure("FindUserMsgBase", "hw", "First signature resolved out of range", pattern1, mask1);
		return nullptr;
	}

	PCHAR pattern2 = "\xFF\xFF\xFF\x0C\x56\x8B\x35\xFF\xFF\xFF\xFF\x57";
	PCHAR mask2 = "???xxxx????x";
	UserMsgBase = FindPattern(pattern2, mask2, UserMsgBase, UserMsgBase + OffsetLayout::kUserMsgSearchWindow, OffsetLayout::kUserMsgListDisplacement);

	if (FarProc(UserMsgBase, HwBase, HwEnd))
	{
		ReportFailure("FindUserMsgBase", "hw", "Second user-message signature not found", pattern2, mask2);
		return nullptr;
	}

	return PUserMsg(**(PDWORD*)UserMsgBase);
}

DWORD AutoOffset::CL_Move(void)
{
	PCHAR pattern1 = "\x56\x57\x33\xFF\x3B\xC7\x0F\x84\x00\x00\x00\x00\x83\xF8\x01\x0F\x84\x00\x00\x00\x00\x83\xF8\x02\x0F\x84\x00\x00\x00\x00\x83\xF8\x03\x75\x22";
	PCHAR mask1 = "xxxxxxxx????xxxxx????xxxxx????xxxxx";
	DWORD Address = FindPattern(pattern1, mask1, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("CL_Move", "hw", "First signature not found", pattern1, mask1);
		return 0;
	}

	PCHAR pattern2 = "\xC3\x90";
	PCHAR mask2 = "xx";
	Address = FindPattern(pattern2, mask2, Address - OffsetLayout::kClMoveStartDelta, HwEnd, OffsetLayout::kClMoveResultOffset);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("CL_Move.2", "hw", "Second signature not found", pattern2, mask2);
		return 0;
	}

	return Address;
}

bool AutoOffset::GlobalTime()
{
	PCHAR pattern = "\x75\x13\xD9\x05\x00\x00\x00\x00\xD8\x1D\x00\x00\x00\x00\xDF\xE0\xF6\xC4\x00\x00\x00\xD9\x05\x00\x00\x00\x00\xDC\x1D\x00\x00\x00\x00\xDF\xE0\xF6\xC4\x41";
	PCHAR mask = "xxxx????xx????xxxx???xx????xx????xxxxx";

	dwSendPacketPointer = FindPattern(pattern, mask, HwBase, HwEnd, 0x1b) + 2;

	if (FarProc(dwSendPacketPointer, HwBase, HwEnd))
	{
		dwSendPacketPointer = 0;
		ReportFailure("GlobalTime", "hw", "sendPacket/GlobalTime signature not found", pattern, mask);
		return false;
	}

	dwSendPacketBackup = *((uintptr_t *)(dwSendPacketPointer));

	EnablePageWrite(dwSendPacketPointer, sizeof(DWORD));
	return true;
}

DWORD AutoOffset::FindUpdateScreen()
{
	PCHAR pattern = "\x55\x8B\xEC\x83\xEC\x10\xA1\xFF\xFF\xFF\xFF\x56\x33\xF6\x3B\xC6\x0F\x85\xFF\xFF\xFF\xFF";
	PCHAR mask = "xxxxxxx????xxxxxxx????";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindUpdateScreen", "hw", "SCR_UpdateScreen signature not found", pattern, mask);
		return 0;
	}

	return Address;
}

DWORD AutoOffset::FindFireBullets()
{
	PCHAR pattern = "\x81\xEC\x08\x01\x00\x00\xB8\x28\x00\x00\x00";
	PCHAR mask = "xxxxxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, ClBase, ClEnd, 0);

	if (FarProc(Address, ClBase, ClEnd))
	{
		ReportFailure("EV_HLDM_FireBullets", "client", "EV_HLDM_FireBullets signature not found (optional bullet trace hook)", pattern, mask, false);
		return 0;
	}

	return Address;
}

DWORD AutoOffset::FindClientState()
{
	PCHAR pattern = "\x8D\x34\x95\xFF\xFF\xFF\xFF\x56\xC7\x46\x38\x00\x00\x80\xBF\x89\x7E\x40\x89\x7E\x44\x89\x7E\x48";
	PCHAR mask = "xxx????xxxxxxxxxxxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);
	
	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindClientState", "hw", "client_state signature not found", pattern, mask);
		return 0;
	}

	const DWORD commandsAddress = *(DWORD*)(Address + OffsetLayout::kClientStateCommandsDisplacement);
	if (FarProc(commandsAddress, HwBase, HwEnd))
	{
		ReportFailure("FindClientState", "hw", "Resolved client_state.commands pointer is out of range", pattern, mask);
		return 0;
	}

	const DWORD state = commandsAddress - offsetof(client_state_t, commands);
	if (FarProc(state, HwBase, HwEnd))
	{
		ReportFailure("FindClientState", "hw", "Resolved client_state pointer is out of range", pattern, mask);
		return 0;
	}

	Sakura::Log::File("[offset] FindClientState layout: commands immediate +0x%X -> 0x%08X",
		OffsetLayout::kClientStateCommandsDisplacement, state);

	return state;
}

DWORD AutoOffset::FindClientStatic()
{
	PCHAR pattern = "\x55\x8B\xEC\xB8\x00\x00\x00\x00\xE8\x00\x00\x00\x00\x53\x8B\x5D\x08\x8D\x8D\x00\x00\x00\x00\x33\xC0\x89\x4D\xE0\x8A\x4B\x60\x56\x57\xF6\xC1\x02\x89\x45\xCC\xC7\x45\x00\x00\x00\x00\x00\xC7\x45\x00\x00\x00\x00\x00\x89\x45\xE8\x66\x89\x45\xDC\x74\x29\x83\xEC\x14\x8D\x73\x04\xB9\x00\x00\x00\x00\x8B\xFC\xF3\xA5\xE8\x00\x00\x00\x00\x50\x68\x00\x00\x00\x00\xE8\x00\x00\x00\x00\x83\xC4\x1C\x5F\x5E\x5B\x8B\xE5\x5D\xC3";
	PCHAR mask = "xxxx????x????xxxxxx????xxxxxxxxxxxxxxxxxx?????xx?????xxxxxxxxxxxxxxxx????xxxxx????xx????x????xxxxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindClientStatic", "hw", "client_static signature not found", pattern, mask);
		return 0;
	}

	return Address;
}

DWORD AutoOffset::FindClParseFuncs()
{
	PCHAR pattern = "\x8B\xB9\xFF\xFF\xFF\xFF\x85\xFF\x74\x29";
	PCHAR mask = "xx????xxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindClParseFuncs", "hw", "CL_ParseServerMessage svc table signature not found", pattern, mask, false);
		return 0;
	}

	const DWORD pfnField = *reinterpret_cast<DWORD*>(Address + 2);
	if (FarProc(pfnField, HwBase, HwEnd))
	{
		ReportFailure("FindClParseFuncs", "hw", "Resolved svc pfnParse field is out of range", pattern, mask, false);
		return 0;
	}

	// The pattern points at the pfnParse field (+8) of entry 0 in the 12-byte svc_func_t table.
	const DWORD table = pfnField - 8;
	if (FarProc(table, HwBase, HwEnd))
	{
		ReportFailure("FindClParseFuncs", "hw", "Resolved svc parse table is out of range", pattern, mask, false);
		return 0;
	}

	return table;
}

DWORD AutoOffset::FindNetMessage()
{
	PCHAR pattern = "\x68\xFF\xFF\xFF\xFF\xE8\xFF\xFF\xFF\xFF\x83\xC4\x04\x6A\x10";
	PCHAR mask = "x????x????xxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindNetMessage", "hw", "CL_FlushEntityPacket net_message signature not found", pattern, mask, false);
		return 0;
	}

	const DWORD netMessage = *reinterpret_cast<DWORD*>(Address + 1);
	if (FarProc(netMessage, HwBase, HwEnd))
	{
		ReportFailure("FindNetMessage", "hw", "Resolved net_message address is out of range", pattern, mask, false);
		return 0;
	}

	return netMessage;
}

DWORD AutoOffset::FindMsgReadCount()
{
	PCHAR pattern = "\xA1\xFF\xFF\xFF\xFF\x89\x45\xFC\xA1";
	PCHAR mask = "x????xxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);
	DWORD displacement = 1;

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR pattern4554 = "\x8B\x2D\xFF\xFF\xFF\xFF\x3D\x00\x00\x80\x3F\x56\x75\x15\xA1\xFF\xFF\xFF\xFF\x50";
		PCHAR mask4554 = "xx????xxxxxxxxx????x";
		Address = FindPattern(pattern4554, mask4554, HwBase, HwEnd, 0);
		if (FarProc(Address, HwBase, HwEnd))
		{
			ReportFailure("FindMsgReadCount", "hw", "CL_ParseServerMessage msg_readcount signature not found", pattern4554, mask4554, false);
			return 0;
		}
		displacement = 2;
	}

	const DWORD readCount = *reinterpret_cast<DWORD*>(Address + displacement);
	if (FarProc(readCount, HwBase, HwEnd))
	{
		ReportFailure("FindMsgReadCount", "hw", "Resolved msg_readcount address is out of range", pattern, mask, false);
		return 0;
	}

	return readCount;
}

DWORD AutoOffset::FindMsgReadString()
{
	PCHAR pattern = "\x53\x56\x33\xDB\x33\xF6\xE8\xFF\xFF\xFF\xFF\x83\xF8\xFF\x74\x13";
	PCHAR mask = "xxxxxxx????xxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR patternOld = "\x53\x56\x33\xDB\x33\xF6\xE8\xFF\xFF\xFF\xFF\x83\xF8\xFF\x74\x1D";
		PCHAR maskOld = "xxxxxxx????xxxxx";
		Address = FindPattern(patternOld, maskOld, HwBase, HwEnd, 0);
		if (FarProc(Address, HwBase, HwEnd))
		{
			ReportFailure("FindMsgReadString", "hw", "MSG_ReadString signature not found", patternOld, maskOld, false);
			return 0;
		}
	}

	return Address;
}

DWORD AutoOffset::FindMsgWriteByte()
{
	PCHAR pattern = "\x55\x8B\xEC\x8B\x45\x08\x6A\x01\x50\xE8\xFF\xFF\xFF\xFF\x8A\x4D\x0C\x83\xC4\x08\x88\x08\x5D\xC3";
	PCHAR mask = "xxxxxxxxxx????xxxxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR pattern4554 = "\x8B\x44\x24\x04\x6A\x01\x50\xE8\xFF\xFF\xFF\xFF\x8A\x4C\x24\x10\x83\xC4\x08\x88\x08\xC3";
		PCHAR mask4554 = "xxxxxxxx????xxxxxxxxxx";
		Address = FindPattern(pattern4554, mask4554, HwBase, HwEnd, 0);
		if (FarProc(Address, HwBase, HwEnd))
		{
			ReportFailure("FindMsgWriteByte", "hw", "MSG_WriteByte signature not found", pattern4554, mask4554, false);
			return 0;
		}
	}

	return Address;
}

DWORD AutoOffset::FindMsgWriteLong()
{
	PCHAR pattern = "\x55\x8B\xEC\x8B\x45\x08\x6A\x04";
	PCHAR mask = "xxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR pattern4554 = "\x8B\x44\x24\x04\x6A\x04\x50\xE8\xFF\xFF\xFF\xFF\x8B\x4C\x24\x10\x83\xC4\x08\x8B\xD1\x88\x08\xC1\xFA\x08\x88\x50\x01\x8B\xD1";
		PCHAR mask4554 = "xxxxxxxx????xxxxxxxxxxxxxxxxxxx";
		Address = FindPattern(pattern4554, mask4554, HwBase, HwEnd, 0);
		if (FarProc(Address, HwBase, HwEnd))
		{
			ReportFailure("FindMsgWriteLong", "hw", "MSG_WriteLong signature not found", pattern4554, mask4554, false);
			return 0;
		}
	}

	return Address;
}

DWORD AutoOffset::FindMsgWriteString()
{
	PCHAR pattern = "\x55\x8B\xEC\x56\x8B\x75\x0C\x85\xF6\x75";
	PCHAR mask = "xxxxxxxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR pattern4554 = "\x56\x8B\x74\x24\x0C\x85\xF6\x75\x16\x8B\x44\x24\x08\x6A\x01\x68\xFF\xFF\xFF\xFF\x50\xE8\xFF\xFF\xFF\xFF\x83\xC4\x0C\x5E";
		PCHAR mask4554 = "xxxxxxxxxxxxxxxx????xx????xxxx";
		Address = FindPattern(pattern4554, mask4554, HwBase, HwEnd, 0);
		if (FarProc(Address, HwBase, HwEnd))
		{
			ReportFailure("FindMsgWriteString", "hw", "MSG_WriteString signature not found", pattern4554, mask4554, false);
			return 0;
		}
	}

	return Address;
}

DWORD AutoOffset::FindMsgReadLong()
{
	PCHAR pattern = "\x8B\x0D\xFF\xFF\xFF\xFF\xA1\xFF\xFF\xFF\xFF\x57\x8D\x79\x04";
	PCHAR mask = "xx????x????xxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindMsgReadLong", "hw", "MSG_ReadLong signature not found", pattern, mask, false);
		return 0;
	}

	return Address;
}

DWORD AutoOffset::FindNetchanTransmit()
{
	DWORD Address = FindPattern("%s:Outgoing message overflow", HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindNetchanTransmit", "hw", "Outgoing-message-overflow string not found");
		return 0;
	}

	DWORD Reference = FindReference(HwBase, HwEnd, Address);

	if (FarProc(Reference, HwBase, HwEnd))
	{
		ReportFailure("FindNetchanTransmit", "hw", "Reference to outgoing-message-overflow string not found");
		return 0;
	}

	Address = Reference - OffsetLayout::kNetchanReferenceDelta;

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindNetchanTransmit", "hw", "Resolved Netchan_TransmitBits address out of range");
		return 0;
	}

	int limit = 0;

	while (*(PBYTE)Address == 0x90) {
		Address += 0x1;
		limit += 1;
		if (limit > 30) break;
	}

	return Address;
}

//DWORD AutoOffset::FindFireBullets()
//{
//	// \x81\xEC\x00\x00\x00\x00\xB8\x00\x00\x00\x00
//	// xx????x????
//
//	// \x81\xEC\x00\x00\x00\x00\xB8\x00\x00\x00\x00\x53\x8B\x9C\x24\x00\x00\x00\x00
//	// xx????x????xxxx????
//	DWORD Address = FindPattern("\x81\xEC\x00\x00\x00\x00\xB8\x00\x00\x00\x00\x53\x8B\x9C\x24\x00\x00\x00\x00",
//		"xx????x????xxxx????", ClBase, ClEnd, 0);
//
//	if (FarProc(Address, ClBase, ClEnd))
//		Error(/*Couldn't find %s.*/"Couldn't find %s.", __FUNCTION__);
//
//	return Address;
//}

DWORD AutoOffset::FindSpeed()
{
	DWORD Address = FindPattern("Texture load: %6.1fms", HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindSpeed", "hw", "String 'Texture load: %6.1fms' not found");
		return 0;
	}

	DWORD Reference = FindReference(HwBase, HwEnd, Address);

	if (FarProc(Reference, HwBase, HwEnd))
	{
		ReportFailure("FindSpeed", "hw", "Reference to 'Texture load' string not found");
		return 0;
	}

	PVOID SpeedPtr = (PVOID)*(DWORD*)(Reference - OffsetLayout::kSpeedReferenceDelta);

	if (FarProc((DWORD)SpeedPtr, HwBase, HwEnd))
	{
		ReportFailure("FindSpeed", "hw", "Resolved speed pointer out of range");
		return 0;
	}

	EnablePageWrite((DWORD)SpeedPtr, sizeof(double));
	return (DWORD)SpeedPtr;
}

PVOID AutoOffset::FindPlayerMove()
{
	DWORD Address = FindPattern("ScreenFade", HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindPlayerMove", "hw", "String 'ScreenFade' not found");
		return nullptr;
	}

	DWORD Reference = FindReference(HwBase, HwEnd, Address);

	const DWORD pointerSlot = OffsetLayout::kPlayerMoveReferenceDelta;
	if (FarProc(Reference, HwBase, HwEnd) || FarProc(Reference + pointerSlot, HwBase, HwEnd))
	{
		ReportFailure("FindPlayerMove", "hw", "Reference to 'ScreenFade' not found");
		return nullptr;
	}

	PVOID Ptr = (PVOID)*(PDWORD)(Reference + pointerSlot);

	if (FarProc((DWORD)Ptr, HwBase, HwEnd))
	{
		ReportFailure("FindPlayerMove", "hw", "Resolved playermove pointer out of range");
		return nullptr;
	}

	return Ptr;
}

DWORD AutoOffset::FindStudioModelRenderer(DWORD StudioDrawModel)
{
	if (!StudioDrawModel)
	{
		ReportFailure("FindStudioModelRenderer", "client", "StudioDrawModel pointer is null");
		return 0;
	}

	const DWORD slot = OffsetLayout::kStudioModelRendererSlot;
	if (!IsValidModulePointer((DWORD)StudioDrawModel) || FarProc((DWORD)StudioDrawModel + slot, ClBase, ClEnd))
	{
		ReportFailure("FindStudioModelRenderer", "client", "StudioDrawModel pointer is out of client.dll range");
		return 0;
	}

	PDWORD retAddress = (*(PDWORD*)((DWORD)StudioDrawModel + slot));

	if (retAddress && !FarProc((DWORD)retAddress, ClBase, ClEnd))
		return *retAddress;

	ReportFailure("FindStudioModelRenderer", "client", "Studio model renderer pattern not found");
	return 0;
}

void AutoOffset::PatchInterpolation()
{
	static bool patched = false;

	if (patched)
		return;

	const BYTE jump = 0xEB;

	auto patch_site = [&](const DWORD address, const char* name, const char* detail) -> bool
	{
		if (FarProc(address, HwBase, HwEnd))
		{
			ReportFailure(name, "hw", detail, nullptr, nullptr, false);
			return false;
		}
		return Sakura::Hooks::Patch((void*)address, &jump, sizeof(jump), name);
	};

	DWORD Push = FindPush(HwBase, HwEnd, "cl_updaterate minimum is %f");
	if (!FarProc(Push, HwBase, HwEnd))
		patch_site(Push - OffsetLayout::kInterpolationPatchDelta, "cl_updaterate minimum", "Interpolation patch site out of range");
	else
		ReportFailure("cl_updaterate minimum", "hw", "String 'cl_updaterate minimum is %f' not found", nullptr, nullptr, false);

	Push = FindPush(HwBase, HwEnd, "cl_updaterate maximum is %f");
	if (!FarProc(Push, HwBase, HwEnd))
		patch_site(Push - OffsetLayout::kInterpolationPatchDelta, "cl_updaterate maximum", "Interpolation patch site out of range");
	else
		ReportFailure("cl_updaterate maximum", "hw", "String 'cl_updaterate maximum is %f' not found", nullptr, nullptr, false);

	Push = FindPush(HwBase, HwEnd, "ex_interp forced up to %i msec\n");
	if (!FarProc(Push, HwBase, HwEnd))
	{
		DWORD Address = FindPattern("\x7D", Push - OffsetLayout::kInterpolationForcedUpSearchBack, Push, 0);
		patch_site(Address, "ex_interp forced up", "Interpolation patch site out of range");
	}
	else
		ReportFailure("ex_interp forced up", "hw", "String 'ex_interp forced up to' not found", nullptr, nullptr, false);

	Push = FindPush(HwBase, HwEnd, "ex_interp forced down to %i msec\n");
	if (!FarProc(Push, HwBase, HwEnd))
		patch_site(Push - OffsetLayout::kInterpolationForcedDownDelta, "ex_interp forced down", "Interpolation patch site out of range");
	else
		ReportFailure("ex_interp forced down", "hw", "String 'ex_interp forced down to' not found", nullptr, nullptr, false);

	patched = true;
}

DWORD AutoOffset::PreS_DynamicSound()
{
	PCHAR signature = "CL_Parse_Sound: ent = %i, cl.max_edicts %i";
	DWORD Push = FindPush(HwBase, HwEnd, signature);

	if (FarProc(Push, HwBase, HwEnd))
	{
		ReportFailure("PreS_DynamicSound", "hw", "String 'CL_Parse_Sound: ent = ...' not found");
		return 0;
	}

	const DWORD first = Push - OffsetLayout::kPreS_DynamicSoundDeltaA;
	if (!FarProc(first, HwBase, HwEnd))
	{
		DWORD Address = Absolute(first);
		if (!FarProc(Address, HwBase, HwEnd))
			return Address;
	}

	const DWORD second = Push - OffsetLayout::kPreS_DynamicSoundDeltaB;
	if (!FarProc(second, HwBase, HwEnd))
	{
		DWORD Address = Absolute(second);
		if (!FarProc(Address, HwBase, HwEnd))
			return Address;
	}

	ReportFailure("PreS_DynamicSound", "hw", "DynamicSound call site resolved out of range");
	return 0;
}

DWORD AutoOffset::Steam_GSInitiateGameConnection()
{
	PCHAR pattern = "\xE8\xFF\xFF\xFF\xFF\x83\xC4\x1C\x8B\xF8";
	PCHAR mask = "x????xxxxx";
	DWORD Address = FindPattern(pattern, mask, HwBase, HwEnd, 0);

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("Steam_GSInitiateGameConnection", "hw", "Call signature not found; SteamID changer hook disabled", pattern, mask, false);
		return 0;
	}

	return Address;
}

DWORD FindCodeAddress(DWORD dwStart, DWORD dwEnd, LPBYTE bCode, UINT CodeSize, INT OpcodeNum, BOOL bPattern)
{
	DWORD i;
	for (i = dwStart; (i + CodeSize) < dwEnd; i++)
	{
		if (bCompareMemory((LPBYTE)i, bCode, CodeSize, bPattern))
			return (DWORD)(i + OpcodeNum);
	}
	return 0;
}

DWORD AutoOffset::FindInterface(DWORD GetStudioModelInterfaceAddress)
{
	if (!GetStudioModelInterfaceAddress)
	{
		ReportFailure("FindInterface", "client", "HUD_GetStudioModelInterface pointer is null");
		return 0;
	}

	if (!IsValidModulePointer(GetStudioModelInterfaceAddress))
	{
		ReportFailure("FindInterface", "client", "HUD_GetStudioModelInterface points outside loaded game modules");
		return 0;
	}

	BYTE studioPattern[] = { 0xbf,0xff,0xff,0xff,0xff,0xc7 };
	PDWORD retAddress = (PDWORD)FindCodeAddress(
		GetStudioModelInterfaceAddress,
		GetStudioModelInterfaceAddress + OffsetLayout::kFindInterfaceSearchWindow,
		studioPattern,
		OffsetLayout::kFindInterfacePatternSize,
		OffsetLayout::kFindInterfaceResultOffset,
		TRUE);
	if (retAddress && IsValidModulePointer((DWORD)retAddress) && IsValidModulePointer(*retAddress))
	{
		return *retAddress;
	}

	ReportFailure("FindInterface", "client", "r_studio_interface_t pattern not found near HUD_GetStudioModelInterface");
	return 0;
}

int* AutoOffset::FindSkyTexNumber()
{
	static int* cached = nullptr;
	static bool failed = false;

	if (cached || failed)
		return cached;

	PCHAR pattern1 = "\xD9\x05\xFF\xFF\xFF\xFF\xD8\x4D\xFF\xDE\xC1\xDC\x1D\xFF\xFF\xFF\xFF\xDF\xE0\xF6\xC4\xFF\x0F\xFF\xFF\xFF\xFF\xFF\x8B\x04\xB5\xFF\xFF\xFF\xFF\x8B\x0C\x85\xFF\xFF\xFF\xFF\xFF\xE8\xFF\xFF\xFF\xFF";
	PCHAR mask1 = "xx????xx?xxxx????xxxx?x?????xxx????xxx?????x????";
	DWORD patternAddress = FindPattern(pattern1, mask1, HwBase, HwEnd, 0);
	DWORD Address = patternAddress + OffsetLayout::kSkyTextureDeltaA;

	if (FarProc(Address, HwBase, HwEnd))
	{
		PCHAR pattern2 = "\xD9\x05\xFF\xFF\xFF\xFF\xD8\x4C\x24\xFF\xDE\xC1\xDC\x1D\xFF\xFF\xFF\xFF\xDF\xE0\xF6\xC4\xFF\x0F\xFF\xFF\xFF\xFF\xFF\x8B\x04\xB5\xFF\xFF\xFF\xFF\x8B\x0C\x85\xFF\xFF\xFF\xFF\xFF\xE8\xFF\xFF\xFF\xFF";
		PCHAR mask2 = "xx????xxx?xxxx????xxxx?x?????xxx????xxx?????x????";
		patternAddress = FindPattern(pattern2, mask2, HwBase, HwEnd, 0);
		Address = patternAddress + OffsetLayout::kSkyTextureDeltaB;

		if (FarProc(Address, HwBase, HwEnd))
		{
			failed = true;
			ReportFailure("FindSkyTexNumber", "hw", "Sky texture signature not found; sky replacement disabled", pattern1, mask1, false);
			return nullptr;
		}
	}

	cached = (int*)*(DWORD*)(Address);

	if (!cached || !IsValidModulePointer((DWORD)cached))
	{
		cached = nullptr;
		failed = true;
		ReportFailure("FindSkyTexNumber", "hw", "Resolved sky texture table pointer is null or out of range; sky replacement disabled", nullptr, nullptr, false);
	}

	return cached;
}

DWORD AutoOffset::FindScreenshot()
{
	DWORD Push = FindPush(HwBase, HwEnd, "HalfLife__.tga");

	if (FarProc(Push, HwBase, HwEnd))
	{
		ReportFailure("FindScreenshot", "hw", "String 'HalfLife__.tga' not found");
		return 0;
	}

	DWORD Address = Push - OffsetLayout::kScreenshotPushDelta;

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindScreenshot", "hw", "Screenshot call site out of range");
		return 0;
	}

	return Address;
}

DWORD AutoOffset::FindSnapshot()
{
	DWORD Push = FindPush(HwBase, HwEnd, "%s%04d.bmp");

	if (FarProc(Push, HwBase, HwEnd))
	{
		ReportFailure("FindSnapshot", "hw", "String '%s%04d.bmp' not found");
		return 0;
	}

	DWORD Address = Push - OffsetLayout::kSnapshotPushDelta;

	if (FarProc(Address, HwBase, HwEnd))
	{
		ReportFailure("FindSnapshot", "hw", "Snapshot call site out of range");
		return 0;
	}

	return Address;
}
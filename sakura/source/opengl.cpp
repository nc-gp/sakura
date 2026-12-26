#include "client.h"
#include "offsets/pattern_scan.h"

glBegin_t pglBegin = NULL;
wglSwapBuffers_t pwglSwapBuffers = NULL;
glClear_t pglClear = NULL;
glColor4f_t pglColor4f = NULL;
glVertex3fv_t pglVertex3fv = NULL;

bool bSmoke = false;

namespace
{
	enum class GLRegister
	{
		Eax,
		Ecx,
		Edx
	};

	DWORD FindModuleString(const char* text, const DWORD start, const DWORD end)
	{
		if (!text || !*text || start >= end)
			return 0;

		const size_t length = strlen(text) + 1;
		if (static_cast<size_t>(end - start) < length)
			return 0;

		for (DWORD address = start; address + length <= end; address++)
		{
			if (memcmp(reinterpret_cast<const void*>(address), text, length) == 0)
				return address;
		}

		return 0;
	}

	bool IsWithinHwModule(const DWORD address, const size_t size)
	{
		const DWORD base = c_Offset.HwBase;
		const DWORD end = base + c_Offset.HwSize;
		if (!base || !c_Offset.HwSize || size > static_cast<size_t>(end - base))
			return false;
		return address >= base && address <= end - static_cast<DWORD>(size);
	}

	// mov [imm32], reg (A3 imm32 / 89 0D imm32 / 89 15 imm32)
	bool ParseStoreImm32(DWORD& cursor, DWORD& slot, GLRegister& reg)
	{
		const BYTE* code = reinterpret_cast<const BYTE*>(cursor);

		if (code[0] == 0xA3)
		{
			reg = GLRegister::Eax;
			slot = *reinterpret_cast<const DWORD*>(cursor + 1);
			cursor += 5;
			return true;
		}

		if (code[0] == 0x89 && (code[1] == 0x0D || code[1] == 0x15))
		{
			reg = code[1] == 0x0D ? GLRegister::Ecx : GLRegister::Edx;
			slot = *reinterpret_cast<const DWORD*>(cursor + 2);
			cursor += 6;
			return true;
		}

		return false;
	}

	// mov reg, [imm32] (A1 imm32 / 8B 0D imm32 / 8B 15 imm32)
	bool ParseLoadImm32(DWORD& cursor, DWORD& slot, GLRegister& reg)
	{
		const BYTE* code = reinterpret_cast<const BYTE*>(cursor);

		if (code[0] == 0xA1)
		{
			reg = GLRegister::Eax;
			slot = *reinterpret_cast<const DWORD*>(cursor + 1);
			cursor += 5;
			return true;
		}

		if (code[0] == 0x8B && (code[1] == 0x0D || code[1] == 0x15))
		{
			reg = code[1] == 0x0D ? GLRegister::Ecx : GLRegister::Edx;
			slot = *reinterpret_cast<const DWORD*>(cursor + 2);
			cursor += 6;
			return true;
		}

		return false;
	}

	// hw.dll resolves GL entry points with SDL_GL_GetProcAddress and caches the
	// result in two engine pointer slots instead of importing opengl32.dll:
	//   push name; call get-proc; add esp, 4;
	//   mov [slotA], reg; mov reg, [slotA]; mov [slotB], reg
	// Hook the engine slots directly so rendering through hw.dll reaches us.
	int PatchEngineProcSlots(const char* procName, PVOID detour)
	{
		if (!procName || !detour || !c_Offset.HwBase || !c_Offset.HwSize)
			return 0;

		const DWORD start = c_Offset.HwBase;
		const DWORD end = start + c_Offset.HwSize;
		DWORD patchedSlots[16] = {};
		int patchedCount = 0;
		int failedCount = 0;

		auto patchSlot = [&](const DWORD slot, const char* suffix)
		{
			for (int i = 0; i < patchedCount; i++)
			{
				if (patchedSlots[i] == slot)
					return;
			}

			if (patchedCount >= static_cast<int>(sizeof(patchedSlots) / sizeof(patchedSlots[0])))
				return;

			char patchName[96];
			snprintf(patchName, sizeof(patchName), "hw.%s.%s", procName, suffix);

			if (Sakura::Hooks::Patch(reinterpret_cast<void*>(slot), &detour, sizeof(detour), patchName))
			{
				patchedSlots[patchedCount++] = slot;
				Sakura::Log::File("[opengl] patched engine %s slot %s at 0x%08X", procName, suffix, slot);
			}
			else
			{
				failedCount++;
			}
		};

		for (DWORD nameAddress = FindModuleString(procName, start, end);
			nameAddress != 0;
			nameAddress = FindModuleString(procName, nameAddress + 1, end))
		{
			DWORD search = start;
			while (true)
			{
				const DWORD pushAddress = Sakura::PatternScan::FindReference(search, end, nameAddress);
				if (!pushAddress)
					break;
				search = pushAddress + 1;

				DWORD cursor = pushAddress + 5;
				if (!IsWithinHwModule(cursor, 20) || *reinterpret_cast<const BYTE*>(cursor) != 0xE8)
					continue;

				cursor += 5; // call rel32
				const BYTE* addEsp = reinterpret_cast<const BYTE*>(cursor);
				if (addEsp[0] != 0x83 || addEsp[1] != 0xC4 || addEsp[2] != 0x04)
					continue;

				cursor += 3;

				DWORD slotA = 0, loadedSlot = 0, slotB = 0;
				GLRegister storeReg = GLRegister::Eax;
				GLRegister loadReg = GLRegister::Eax;
				GLRegister copyReg = GLRegister::Eax;

				if (!IsWithinHwModule(cursor, 20) || !ParseStoreImm32(cursor, slotA, storeReg))
					continue;
				if (!IsWithinHwModule(cursor, 20) || !ParseLoadImm32(cursor, loadedSlot, loadReg))
					continue;
				if (!IsWithinHwModule(cursor, 20) || !ParseStoreImm32(cursor, slotB, copyReg))
					continue;

				if (loadedSlot != slotA || copyReg != loadReg || slotA == slotB)
					continue;
				if (!IsWithinHwModule(slotA, sizeof(PVOID)) || !IsWithinHwModule(slotB, sizeof(PVOID)))
					continue;

				// Only patch slots that the engine has already resolved.
				if (!*reinterpret_cast<const PVOID*>(slotA) || !*reinterpret_cast<const PVOID*>(slotB))
					continue;

				patchSlot(slotA, "slotA");
				patchSlot(slotB, "slotB");
			}
		}

		if (patchedCount == 0)
		{
			Sakura::Log::File("[opengl] warning: engine %s pointer slots not found (patched=%d failed=%d)", procName, patchedCount, failedCount);
			c_Offset.ReportFailure("OpenGL", "hw", "engine GL proc slots not found; GL export hooks may be bypassed", nullptr, nullptr, false);
		}
		else if (failedCount > 0)
		{
			Sakura::Log::File("[opengl] warning: %d engine %s slot patch(es) failed", failedCount, procName);
		}

		return patchedCount;
	}
}

void APIENTRY Hooked_glBegin(GLenum mode)
{
	bSmoke = false;

	if (cvar.visual_nosmoke && mode == GL_QUADS)
	{
		GLfloat smokecol[4];

		glGetFloatv(GL_CURRENT_COLOR, smokecol);

		if ((smokecol[0] == smokecol[1]) && (smokecol[0] == smokecol[2]) && (smokecol[0] != 0.0) && smokecol[0] != 1.0)
			bSmoke = true;
	}

	pglBegin(mode);
}

void APIENTRY Hooked_glVertex3fv(GLfloat* v)
{
	if(bSmoke)
		return;

	pglVertex3fv(v);
}

BOOL APIENTRY Hooked_wglSwapBuffers(HDC hdc)
{
	if (hdc)
		HookImGui(hdc);

	return pwglSwapBuffers(hdc);
}

void APIENTRY Hooked_glClear(GLbitfield mask)
{
	if (mask == GL_DEPTH_BUFFER_BIT)
	{
		mask |= GL_DEPTH_BUFFER_BIT;
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	}

	pglClear(mask);
}

void APIENTRY Hooked_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha)
{
	if (Sakura::Chams::world)
	{
		if (cvar.chams_world == 1 || cvar.chams_world == 3)
			red = Sakura::Chams::worldColor.r, green = Sakura::Chams::worldColor.g, blue = Sakura::Chams::worldColor.b;
		if (cvar.chams_world == 2)
			red = Sakura::Chams::worldColor.r * red, green = Sakura::Chams::worldColor.g * green, blue = Sakura::Chams::worldColor.b * blue;
	}

	if (Sakura::Chams::viewmodel)
	{
		if (cvar.chams_view_model == 1 || cvar.chams_view_model == 3)
			red = Sakura::Chams::viewmodelColor.r, green = Sakura::Chams::viewmodelColor.g, blue = Sakura::Chams::viewmodelColor.b;
		if (cvar.chams_view_model == 2)
			red = Sakura::Chams::viewmodelColor.r * red, green = Sakura::Chams::viewmodelColor.g * green, blue = Sakura::Chams::viewmodelColor.b * blue;
	}

	if (Sakura::Chams::player)
	{
		if (cvar.chams_player == 1 || cvar.chams_player == 3)
			red = Sakura::Chams::playerColor.r, green = Sakura::Chams::playerColor.g, blue = Sakura::Chams::playerColor.b;
		if (cvar.chams_player == 2)
			red = Sakura::Chams::playerColor.r * red, green = Sakura::Chams::playerColor.g * green, blue = Sakura::Chams::playerColor.b * blue;
	}

	if (Sakura::Chams::playerFake)
	{
		if (cvar.misc_backtrack_chams == 1 || cvar.misc_backtrack_chams == 3)
			red = Sakura::Chams::playerFakeColor.r, green = Sakura::Chams::playerFakeColor.g, blue = Sakura::Chams::playerFakeColor.b;
		if (cvar.misc_backtrack_chams == 2)
			red = Sakura::Chams::playerFakeColor.r * red, green = Sakura::Chams::playerFakeColor.g * green, blue = Sakura::Chams::playerFakeColor.b * blue;
	}

	if (Sakura::Chams::localFakePlayer)
	{
		if (cvar.visual_fakelag_history_local_chams == 1 || cvar.visual_fakelag_history_local_chams == 3)
			red = Sakura::Chams::localFakePlayerColor.r, green = Sakura::Chams::localFakePlayerColor.g, blue = Sakura::Chams::localFakePlayerColor.b;
		if (cvar.visual_fakelag_history_local_chams == 2)
			red = Sakura::Chams::localFakePlayerColor.r * red, green = Sakura::Chams::localFakePlayerColor.g * green, blue = Sakura::Chams::localFakePlayerColor.b * blue;
	}

	if (Sakura::Chams::localPlayer)
	{
		if (cvar.chams_local == 1 || cvar.chams_local == 3)
			red = Sakura::Chams::localPlayerColor.r, green = Sakura::Chams::localPlayerColor.g, blue = Sakura::Chams::localPlayerColor.b;
		if (cvar.chams_local == 2)
			red = Sakura::Chams::localPlayerColor.r * red, green = Sakura::Chams::localPlayerColor.g * green, blue = Sakura::Chams::localPlayerColor.b * blue;
	}

	pglColor4f(red, green, blue, alpha);
}

bool Sakura::OpenGL::Hook()
{
	if (!g_Studio.IsHardware || g_Studio.IsHardware() != 1)
	{
		c_Offset.ReportFailure("OpenGL", "env", "Please run game in OpenGL renderer mode");
		return false;
	}

	const char* szOpenGLModuleName = "opengl32.dll";

	pwglSwapBuffers = (decltype(pwglSwapBuffers))DetourFindFunction(szOpenGLModuleName, "wglSwapBuffers");
	pglBegin = (decltype(pglBegin))DetourFindFunction(szOpenGLModuleName, "glBegin");
	pglClear = (decltype(pglClear))DetourFindFunction(szOpenGLModuleName, "glClear");
	pglColor4f = (decltype(pglColor4f))DetourFindFunction(szOpenGLModuleName, "glColor4f");
	pglVertex3fv = (decltype(pglVertex3fv))DetourFindFunction(szOpenGLModuleName, "glVertex3fv");

	if (!pwglSwapBuffers || !pglBegin || !pglClear || !pglColor4f || !pglVertex3fv)
	{
		c_Offset.ReportFailure("OpenGL", "env", "Required OpenGL entry points not found in opengl32.dll");
		return false;
	}

	Sakura::Hooks::Attach(&(PVOID&)pwglSwapBuffers, Hooked_wglSwapBuffers, "wglSwapBuffers");
	Sakura::Hooks::Attach(&(PVOID&)pglBegin, Hooked_glBegin, "glBegin");
	Sakura::Hooks::Attach(&(PVOID&)pglClear, Hooked_glClear, "glClear");
	Sakura::Hooks::Attach(&(PVOID&)pglColor4f, Hooked_glColor4f, "glColor4f");
	Sakura::Hooks::Attach(&(PVOID&)pglVertex3fv, Hooked_glVertex3fv, "glVertex3fv");

	// Steam hw.dll resolves these via SDL_GL_GetProcAddress and calls the
	// cached driver pointers, bypassing the opengl32.dll export detours.
	PatchEngineProcSlots("glBegin", reinterpret_cast<PVOID>(Hooked_glBegin));
	PatchEngineProcSlots("glClear", reinterpret_cast<PVOID>(Hooked_glClear));
	PatchEngineProcSlots("glColor4f", reinterpret_cast<PVOID>(Hooked_glColor4f));
	PatchEngineProcSlots("glVertex3fv", reinterpret_cast<PVOID>(Hooked_glVertex3fv));

	return true;
}

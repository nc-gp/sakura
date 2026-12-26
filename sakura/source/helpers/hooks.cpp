#include "../client.h"

#include <string>
#include <vector>

namespace
{
	struct DetourEntry
	{
		PVOID* target;
		PVOID detour;
		std::string name;
	};

	struct PatchEntry
	{
		void* address = nullptr;
		std::vector<BYTE> original;
		std::string name;
	};

	std::vector<DetourEntry> g_detours;
	std::vector<PatchEntry> g_patches;
}

bool Sakura::Hooks::Attach(PVOID* target, PVOID detour, const char* name)
{
	if (!target || !*target || !detour)
	{
		Sakura::Log::File("Hook manager: invalid hook '%s'", name ? name : "(null)");
		return false;
	}

	if (DetourTransactionBegin() != NO_ERROR)
		return false;

	DetourUpdateThread(GetCurrentThread());

	if (DetourAttach(target, detour) != NO_ERROR)
	{
		DetourTransactionAbort();
		Sakura::Log::File("Hook manager: failed to attach '%s'", name);
		return false;
	}

	if (DetourTransactionCommit() != NO_ERROR)
	{
		Sakura::Log::File("Hook manager: failed to commit '%s'", name);
		return false;
	}

	g_detours.push_back({ target, detour, name ? name : "unnamed" });

	return true;
}

bool Sakura::Hooks::Patch(void* address, const void* data, size_t size, const char* name)
{
	if (!address || !data || size == 0)
		return false;

	DWORD oldProtect = 0;

	if (!VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect))
	{
		Sakura::Log::File("Hook manager: failed to unprotect '%s'", name ? name : "(null)");
		return false;
	}

	PatchEntry entry;
	entry.address = address;
	entry.original.resize(size);
	memcpy(entry.original.data(), address, size);
	entry.name = name ? name : "unnamed";

	g_patches.push_back(entry);

	memcpy(address, data, size);

	VirtualProtect(address, size, oldProtect, &oldProtect);
	FlushInstructionCache(GetCurrentProcess(), address, size);

	return true;
}

void Sakura::Hooks::RestoreAll()
{
	if (!g_detours.empty())
	{
		if (DetourTransactionBegin() == NO_ERROR)
		{
			DetourUpdateThread(GetCurrentThread());

			for (auto& entry : g_detours)
				DetourDetach(entry.target, entry.detour);

			DetourTransactionCommit();
		}

		g_detours.clear();
	}

	// reverse order, so patches that overlap unwind correctly
	for (auto it = g_patches.rbegin(); it != g_patches.rend(); ++it)
	{
		DWORD oldProtect = 0;

		if (!VirtualProtect(it->address, it->original.size(), PAGE_EXECUTE_READWRITE, &oldProtect))
		{
			Sakura::Log::File("Hook manager: failed to unprotect '%s' while restoring", it->name.c_str());
			continue;
		}

		memcpy(it->address, it->original.data(), it->original.size());

		VirtualProtect(it->address, it->original.size(), oldProtect, &oldProtect);
		FlushInstructionCache(GetCurrentProcess(), it->address, it->original.size());
	}

	g_patches.clear();
}

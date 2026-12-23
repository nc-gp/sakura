#ifndef _HOOKS_
#define _HOOKS_

namespace Sakura
{
	namespace Hooks
	{
		// Registers a Detours hook; detached again by RestoreAll().
		bool Attach(PVOID* target, PVOID detour, const char* name);

		// Writes bytes to memory, remembering the original ones for RestoreAll().
		bool Patch(void* address, const void* data, size_t size, const char* name);

		// Detaches every registered hook and restores every patch (reverse order).
		void RestoreAll();
	};
};

#endif

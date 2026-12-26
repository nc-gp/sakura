#ifndef _PATTERN_SCAN_
#define _PATTERN_SCAN_

#include <windows.h>

namespace Sakura
{
	namespace PatternScan
	{
		// Scans [start, end) for pattern bytes at mask positions marked with 'x'.
		// The mask length is authoritative: pattern string literals may contain
		// embedded NUL bytes for fixed zero opcodes/operands.
		DWORD FindPattern(PCHAR pattern, PCHAR mask, DWORD start, DWORD end, DWORD offset);

		// Scans [start, end) for an exact byte string (no wildcard mask).
		DWORD FindPattern(PCHAR pattern, DWORD start, DWORD end, DWORD offset);

		// Resolves a 32-bit relative CALL/JMP operand at Addr (rel32 + 4 + Addr).
		DWORD Absolute(DWORD addr);

		// CompareMemory treats 0xFF bytes in buff2 (the clone) as wildcards.
		BOOL CompareMemory(const UCHAR* buff1, const UCHAR* buff2, UINT size);
		ULONG FindMemoryClone(ULONG start, ULONG end, ULONG clone, UINT size);

		// Finds a push imm32 instruction (0x68 + 4-byte address).
		ULONG FindReference(ULONG start, ULONG end, ULONG address);
	}
}

#endif

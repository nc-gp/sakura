#include "pattern_scan.h"

#include <cstring>

DWORD Sakura::PatternScan::FindPattern(PCHAR pattern, PCHAR mask, DWORD start, DWORD end, DWORD offset)
{
	if (!pattern || !mask || start >= end)
		return 0;

	const size_t patternLength = std::strlen(mask);
	if (patternLength == 0 || static_cast<size_t>(end - start) <= patternLength)
		return 0;

	for (DWORD i = start; i < end - patternLength; i++)
	{
		bool found = true;
		for (size_t idx = 0; idx < patternLength; idx++)
		{
			if (mask[idx] == 'x' && pattern[idx] != *(PCHAR)(i + idx))
			{
				found = false;
				break;
			}
		}

		if (found)
			return i + offset;
	}

	return 0;
}

DWORD Sakura::PatternScan::FindPattern(PCHAR pattern, DWORD start, DWORD end, DWORD offset)
{
	if (!pattern)
		return 0;

	if (start > end)
	{
		const DWORD reverse = end;
		end = start;
		start = reverse;
	}

	if (start >= end)
		return 0;

	const size_t patternLength = std::strlen(pattern);
	if (patternLength == 0 || static_cast<size_t>(end - start) <= patternLength)
		return 0;

	for (DWORD i = start; i < end - patternLength; i++)
	{
		bool found = true;
		for (size_t idx = 0; idx < patternLength; idx++)
		{
			if (pattern[idx] != *(PCHAR)(i + idx))
			{
				found = false;
				break;
			}
		}

		if (found)
			return i + offset;
	}

	return 0;
}

DWORD Sakura::PatternScan::Absolute(DWORD addr)
{
	return addr + *(DWORD*)addr + 4;
}

BOOL Sakura::PatternScan::CompareMemory(const UCHAR* buff1, const UCHAR* buff2, UINT size)
{
	for (UINT i = 0; i < size; i++, buff1++, buff2++)
	{
		if ((*buff1 != *buff2) && (*buff2 != 0xFF))
			return FALSE;
	}

	return TRUE;
}

ULONG Sakura::PatternScan::FindMemoryClone(ULONG start, ULONG end, ULONG clone, UINT size)
{
	for (ULONG address = start; (address + size) < end; address++)
	{
		if (CompareMemory((const UCHAR*)address, (const UCHAR*)clone, size))
			return address;
	}

	return 0;
}

ULONG Sakura::PatternScan::FindReference(ULONG start, ULONG end, ULONG address)
{
	UCHAR pattern[5];
	pattern[0] = 0x68;
	*(ULONG*)&pattern[1] = address;
	return FindMemoryClone(start, end, reinterpret_cast<ULONG>(pattern), sizeof(pattern));
}

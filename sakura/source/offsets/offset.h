#ifndef _OFFSET_
#define _OFFSET_

#include <string>
#include <vector>

#define RENDERTYPE_UNDEFINED	0
#define RENDERTYPE_SOFTWARE		1
#define RENDERTYPE_HARDWARE		2
#define RENDERTYPE_D3D			3

struct OffsetDiagnostic
{
	std::string name;
	std::string detail;
	std::string module;
	std::string pattern;
	std::string mask;
	DWORD moduleBase = 0;
	DWORD moduleSize = 0;
	DWORD moduleTimestamp = 0;
	DWORD moduleChecksum = 0;
	bool critical = true;
};

class AutoOffset
{
private:
	DWORD dwOldPageProtection = 0;
	std::string ResolveModuleInfo(const char* moduleKey, DWORD& base, DWORD& size);

public:
	DWORD HwBase = 0, HwSize = 0, HwEnd = 0;
	std::vector<OffsetDiagnostic> Diagnostics;
	std::string RendererError;

	void ReportFailure(const char* name, const char* moduleKey, const char* detail, const char* pattern = nullptr, const char* mask = nullptr, bool critical = true);
	bool HasCriticalFailures() const;
	void LogDiagnosticsSummary();
	bool IsValidModulePointer(DWORD address) const;
	DWORD ClBase = 0, ClSize = 0, ClEnd = 0;
	DWORD UiBase = 0, UiSize = 0, UiEnd = 0;
	DWORD HlBase = 0, HlSize = 0, HlEnd = 0;

	DWORD dwSendPacketPointer = 0, dwSendPacketBackup = 0, dwSpeedPointer = 0;

	BOOL __comparemem(const UCHAR *buff1, const UCHAR *buff2, UINT size);
	ULONG __findmemoryclone(const ULONG start, const ULONG end, const ULONG clone, UINT size);
	ULONG __findreference(const ULONG start, const ULONG end, const ULONG address);

	DWORD FarProc(const DWORD Address, DWORD LB, DWORD HB) const;
	BYTE HLType = 0;

	bool GlobalTime(); 
	DWORD FindUpdateScreen();
	DWORD FindFireBullets();
	void PatchInterpolation(void);
	unsigned Absolute(DWORD Addr);

	bool GetRendererInfo();
	bool EnablePageWrite(DWORD addr, DWORD size);
	bool RestorePageProtection(DWORD addr, DWORD size);
	
	int* FindSkyTexNumber();

	PVOID ClientFuncs();
	PVOID EngineFuncs();
	PVOID StudioFuncs();
	PVOID FindPlayerMove(void);
	DWORD FindStudioModelRenderer(DWORD StudioDrawModel);
	DWORD GetModuleSize(const DWORD Address);
	DWORD CL_Move(void);
	DWORD FindSpeed(void);
	DWORD PreS_DynamicSound(void);
	DWORD Steam_GSInitiateGameConnection(void);
	DWORD FindInterface(DWORD GetStudioModelInterfaceAddress);
	DWORD FindClientState();
	DWORD FindClientStatic();
	DWORD FindNetchanTransmit();
	DWORD FindClParseFuncs();
	DWORD FindNetMessage();
	DWORD FindMsgReadCount();
	DWORD FindMsgReadString();
	DWORD FindMsgReadLong();
	DWORD FindMsgWriteByte();
	DWORD FindMsgWriteLong();
	DWORD FindMsgWriteString();
	//DWORD FindFireBullets();
	PUserMsg FindUserMsgBase();
	DWORD FindScreenshot();
	DWORD FindSnapshot();
};
extern AutoOffset c_Offset;

#endif
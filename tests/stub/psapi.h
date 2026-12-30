#pragma once
#include <windows.h>
typedef struct { void *lpBaseOfDll; DWORD SizeOfImage; void *EntryPoint; } MODULEINFO;
BOOL K32GetModuleInformation(HANDLE, HMODULE, MODULEINFO *, DWORD); BOOL K32EnumProcessModules(HANDLE, HMODULE *, DWORD, DWORD *);

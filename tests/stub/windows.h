// Just enough of Windows to compile native-mods-bridge.c on Linux (with -fshort-wchar).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef wchar_t WCHAR; typedef WCHAR *LPWSTR; typedef const WCHAR *LPCWSTR; typedef unsigned char BYTE; typedef uint32_t DWORD; typedef int32_t LONG; typedef int BOOL;
typedef unsigned long long ULONGLONG; typedef size_t SIZE_T; typedef void *HANDLE, *LPVOID; typedef const void *LPCVOID; typedef struct HINST__ *HMODULE; typedef HMODULE HINSTANCE;
#define WINAPI
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define __declspec(x)
#define PAGE_READONLY 2
#define PAGE_READWRITE 4
#define PAGE_EXECUTE_READ 0x20
#define PAGE_EXECUTE_READWRITE 0x40
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define GENERIC_READ 1
#define OPEN_EXISTING 3
#define CP_UTF8 65001
#define LOAD_WITH_ALTERED_SEARCH_PATH 8
#define DLL_PROCESS_ATTACH 1
#define GET_MODULE_HANDLE_EX_FLAG_PIN 1
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 4
typedef struct { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef struct { FILETIME ftLastWriteTime; } WIN32_FILE_ATTRIBUTE_DATA;
enum { GetFileExInfoStandard };
typedef struct { unsigned short wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
typedef struct { void *BaseAddress; DWORD Protect; } MEMORY_BASIC_INFORMATION, *PMEMORY_BASIC_INFORMATION;
typedef struct { DWORD VirtualAddress, Size; } IMAGE_DATA_DIRECTORY;
typedef struct { unsigned short e_magic, pad[29]; LONG e_lfanew; } IMAGE_DOS_HEADER;
typedef struct { DWORD Signature; struct { unsigned short Machine, NumberOfSections; DWORD TimeDateStamp, a, b; unsigned short c, d; } FileHeader;
  struct { unsigned short Magic; BYTE v[2]; DWORD s[3], AddressOfEntryPoint, BaseOfCode; ULONGLONG ImageBase; DWORD al[2]; unsigned short ver[6]; DWORD w, SizeOfImage, SizeOfHeaders, ck; unsigned short ss, dc; ULONGLONG st[4]; DWORD lf, NumberOfRvaAndSizes; IMAGE_DATA_DIRECTORY DataDirectory[16]; } OptionalHeader; } IMAGE_NT_HEADERS64;
typedef struct { DWORD OriginalFirstThunk, TimeDateStamp, ForwarderChain, Name, FirstThunk; } IMAGE_IMPORT_DESCRIPTOR;
void GetLocalTime(SYSTEMTIME *); BOOL VirtualProtect(void *, SIZE_T, DWORD, DWORD *); SIZE_T VirtualQuery(LPCVOID, PMEMORY_BASIC_INFORMATION, SIZE_T);
DWORD GetFileAttributesW(LPCWSTR); BOOL GetFileAttributesExW(LPCWSTR, int, void *); LONG CompareFileTime(const FILETIME *, const FILETIME *);
DWORD GetEnvironmentVariableW(LPCWSTR, LPWSTR, DWORD); BOOL SetEnvironmentVariableW(LPCWSTR, LPCWSTR);
HMODULE GetModuleHandleW(LPCWSTR); BOOL GetModuleHandleExW(DWORD, LPCWSTR, HMODULE *); HMODULE LoadLibraryExW(LPCWSTR, HANDLE, DWORD); BOOL FreeLibrary(HMODULE); DWORD GetModuleFileNameW(HMODULE, LPWSTR, DWORD);
LONG InterlockedExchange(volatile LONG *, LONG); void Sleep(DWORD); DWORD GetLastError(void); BOOL CreateDirectoryW(LPCWSTR, void *); BOOL DisableThreadLibraryCalls(HMODULE);
HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, void *, DWORD, DWORD, HANDLE); BOOL ReadFile(HANDLE, void *, DWORD, DWORD *, void *); BOOL CloseHandle(HANDLE); HANDLE GetCurrentProcess(void);
HANDLE CreateThread(void *, SIZE_T, DWORD (*)(LPVOID), void *, DWORD, void *); int WideCharToMultiByte(unsigned, DWORD, LPCWSTR, int, char *, int, void *, void *);
int _snwprintf(WCHAR *, size_t, const WCHAR *, ...); FILE *_wfopen(LPCWSTR, LPCWSTR); int _wcsicmp(LPCWSTR, LPCWSTR); int _wcsnicmp(LPCWSTR, LPCWSTR, size_t);
size_t wcslen(LPCWSTR); WCHAR *wcscpy(WCHAR *, LPCWSTR); WCHAR *wcsrchr(LPCWSTR, WCHAR);

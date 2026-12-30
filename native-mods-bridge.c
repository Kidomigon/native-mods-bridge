// Native Mods Bridge 1.0.1 - lets mods made for the classic runners (VODKA, Tequila classic) work with
// Tequila's native PC version. Does nothing in classic. No game code or data is in here.
//  * starts VISE (xinput1_4.dll beside tequila.exe), which the native version does not load itself
//  * shows mods the game's original size, which many of them check
//  * keeps VISE from storing mod data in the story save, which does not reach the save here: mods then use their own file
//  * points Achievements.dll at the real game and passes it the progress Tequila records
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define STAMP 0x6AF783D4u
#define ORIG_SIZE 0x0B06D000u
#define ORIG_ENTRY 0x056A1EC8u
#define TICK 0x4F677A0u           // hooked by Tequila as one of its last start-up steps
#define SLOT_BYTES 0x6794070u     // game's import of HCHttpCallRequestSetRequestBodyBytes
#define SLOT_STRING 0x6794078u    // ... SetRequestBodyString
static WCHAR root[MAX_PATH], mods[MAX_PATH]; static volatile LONG ready; static HMODULE ach; static BYTE *game; static FILE *lf; static HMODULE self;
// One write per line: two threads use this.
static void say(const char *f, ...) { if (!lf) return; char b[4096]; SYSTEMTIME t; GetLocalTime(&t); int n = snprintf(b, 32, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
  va_list a; va_start(a, f); vsnprintf(b + n, sizeof b - n - 1, f, a); va_end(a); strcat(b, "\n"); fputs(b, lf); fflush(lf); }
// a + b, or FALSE and an empty path when that is too long (_snwprintf leaves the end off then).
static BOOL join(WCHAR *to, const WCHAR *a, const WCHAR *b) { int n = _snwprintf(to, MAX_PATH, L"%ls%ls", a, b); if (n >= 0 && n < MAX_PATH) return TRUE; *to = 0; return FALSE; }
static void openLog(void) { WCHAR p[MAX_PATH]; if (join(p, root, L"\\logs")) CreateDirectoryW(p, NULL); if (join(p, root, L"\\logs\\native-mods-bridge.log")) lf = _wfopen(p, L"w"); }
// What the native version has no library for: the same "not there" answer Tequila gives.
__declspec(dllexport) long HCHttpCallRequestSetRequestBodyBytes(void *c, const void *b, unsigned n) { (void)c; (void)b; (void)n; return (long)0x80004001; }
__declspec(dllexport) long HCHttpCallRequestSetRequestBodyString(void *c, const char *s) { (void)c; (void)s; return (long)0x80004001; }
// A page that also holds code must stay runnable while it is written: other threads may be in it.
static BOOL put(void *at, const void *v, size_t n) { MEMORY_BASIC_INFORMATION i; DWORD o, rw = VirtualQuery(at, &i, sizeof i) && (i.Protect & 0xF0) ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE; if (!VirtualProtect(at, n, rw, &o)) return FALSE; memcpy(at, v, n); VirtualProtect(at, n, o, &o); return TRUE; }
static DWORD (WINAPI *realName)(HANDLE, HMODULE, LPWSTR, DWORD);
static DWORD WINAPI name(HANDLE p, HMODULE m, LPWSTR b, DWORD n) {
  const WCHAR *as = NULL; DWORD r = realName(p, m, b, n);
  if (!m || (BYTE *)m == game) as = L"larp-image-b99f876b74d4a77f.dll"; else if (r && !_wcsnicmp(b, L"larp-image-", 11)) as = L"helper.dll";
  if (as && b && n > wcslen(as)) { wcscpy(b, as); r = (DWORD)wcslen(as); } return r; }
static BOOL patchImport(HMODULE m, const char *fn, void *to, void **old) {
  BYTE *b = (BYTE *)m; IMAGE_NT_HEADERS64 *nt = (void *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
  DWORD at = nt->OptionalHeader.DataDirectory[1].VirtualAddress; if (!at) return FALSE;   // imports nothing
  // Packed files can lack the list of names. The other list holds addresses by now, not names: leave those alone.
  for (IMAGE_IMPORT_DESCRIPTOR *d = (void *)(b + at); d->Name; d++) { if (!d->OriginalFirstThunk) continue; ULONGLONG *l = (void *)(b + d->OriginalFirstThunk), *t = (void *)(b + d->FirstThunk);
    for (; *l; l++, t++) if (!(*l >> 63) && !strcmp((char *)b + (DWORD)*l + 2, fn)) { *old = (void *)*t; return put(t, &to, 8); } }
  return FALSE; }
static SIZE_T WINAPI query(LPCVOID a, PMEMORY_BASIC_INFORMATION i, SIZE_T n) { if (!ready) { if (i && n) memset(i, 0, n); return 0; } return VirtualQuery(a, i, n); }
static BOOL gateOk, nameOk; static DWORD achError;
// Runs in our DllMain: the mod's own thread cannot begin before both lookups are ours.
static void early(void) {
  WCHAR p[MAX_PATH]; void *old; if (!join(p, mods, L"\\Achievements.dll") || GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) return;
  static const WCHAR *const set[3][2] = {{L"LARP_ACHIEVEMENTS", L"1"}, {L"LARP_ACHIEVEMENT_TOASTS", L"off"}, {L"LARP_PAUSE_ENTRIES", L"0"}}; BOOL ours[3];
  for (int i = 0; i < 3; i++) if ((ours[i] = !GetEnvironmentVariableW(set[i][0], NULL, 0))) SetEnvironmentVariableW(set[i][0], set[i][1]);
  if (GetModuleHandleW(L"Achievements.dll")) return;   // loaded before us: too late to help it
  ach = LoadLibraryExW(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
  if (!ach) { achError = GetLastError(); for (int i = 0; i < 3; i++) if (ours[i]) SetEnvironmentVariableW(set[i][0], NULL); return; }   // Tequila shows its own then
  nameOk = patchImport(ach, "K32GetModuleBaseNameW", (void *)name, (void **)&realName); gateOk = patchImport(ach, "VirtualQuery", (void *)query, &old); }
// End of the {...} an id belongs to: the one after it ("5":{...}) or the one around it ({"id":"5",...}).
// A plain value ("5":true) ends right there.
static char *entryEnd(char *p) { p += strspn(p, " \t\r\n"); int d = *p != ':';
  if (!d) { p++; p += strspn(p, " \t\r\n"); if (*p != '{') { if (*p == '"') { while (*++p && *p != '"') if (*p == '\\' && p[1]) p++; if (*p) p++; } return p; } }
  for (; *p; p++) { if (*p == '"') { while (*++p && *p != '"') if (*p == '\\' && p[1]) p++; if (!*p) break; } else if (*p == '{') d++; else if (*p == '}' && --d <= 0) return p; } return NULL; }
static void achievements(void) {
  void *mine[2] = { (void *)HCHttpCallRequestSetRequestBodyBytes, (void *)HCHttpCallRequestSetRequestBodyString };
  if (!ach) { if (achError) say("achievements: Achievements.dll did not load (%lu)", achError); else say("achievements: no Achievements.dll in mods (or it loaded before this file)"); return; }
  say("achievements: loaded, name lookup %d, gate %d", nameOk, gateOk);
  // The mod checks that these slots lead to functions of these names.
  if (!put(game + SLOT_BYTES, mine, 16)) { say("achievements: slots not writable"); return; }
  InterlockedExchange(&ready, 1);
  for (int i = 0; i < 1200 && *(void **)(game + SLOT_STRING) == mine[1]; i++) Sleep(100);
  if (*(void **)(game + SLOT_STRING) == mine[1]) { say("achievements: the mod did not attach"); return; }
  say("achievements: the mod is attached");
  WCHAR dd[MAX_PATH], f[MAX_PATH]; DWORD dn = GetEnvironmentVariableW(L"LARP_DATA_DIR", dd, MAX_PATH);
  if (!dn || dn >= MAX_PATH || !join(f, dd, L"\\7952987A\\achievements.json")) { say("achievements: no data folder, or its path is too long; progress is not passed on"); return; }
  int sent[64] = {0}; FILETIME last = {0}; static char t[65536], body[8192];
  for (;; Sleep(1500)) { WIN32_FILE_ATTRIBUTE_DATA fa; if (!GetFileAttributesExW(f, GetFileExInfoStandard, &fa) || !CompareFileTime(&fa.ftLastWriteTime, &last)) continue;
    HANDLE h = CreateFileW(f, GENERIC_READ, 7, NULL, OPEN_EXISTING, 0, NULL); if (h == INVALID_HANDLE_VALUE) continue; DWORD n = 0; BOOL r = ReadFile(h, t, sizeof t - 1, &n, NULL); CloseHandle(h); if (!r || !n) continue; t[n] = 0;
    char *q = strstr(t, "\"entries\""); if (!q || !strrchr(t, '}')) continue; last = fa.ftLastWriteTime; q += 9;
    int k = 0, len = sprintf(body, "{\"action\":\"progressUpdate\",\"serviceConfigId\":\"native\",\"titleId\":2035456122,\"userId\":\"0\",\"achievements\":[");
    while ((q = strchr(q, '"'))) { char *e2; long id = strtol(q + 1, &e2, 10); if (e2 == q + 1 || *e2 != '"') { q++; continue; }
      char *end = entryEnd(e2 + 1); if (!end) break; q = end; char *pc = strstr(e2, "\"percent\""); if (!pc || pc > end) continue; pc = strchr(pc, ':'); if (!pc) break; int v = atoi(pc + 1);
      if (id > 0 && id <= 54 && v > sent[id] && v <= 100 && len < 7900) { len += sprintf(body + len, "%s{\"id\":\"%ld\",\"percentComplete\":%d}", k++ ? "," : "", id, v); sent[id] = v; } }
    if (k) { strcpy(body + len, "]}"); ((long (*)(void *, const char *))*(void **)(game + SLOT_STRING))(NULL, body); say("achievements: passed on %d: %s", k, strchr(body, '[')); } } }
static BOOL WINAPI info(HANDLE p, HMODULE m, MODULEINFO *i, DWORD n) { BOOL r = K32GetModuleInformation(p, m, i, n); if (r && (BYTE *)m == game) i->SizeOfImage = ORIG_SIZE; return r; }
static HMODULE done[256]; static int dones;
static void sizes(void) { static HMODULE all[2048]; DWORD n = 0; WCHAR p[MAX_PATH], plug[MAX_PATH]; if (!join(plug, root, L"\\plugins\\")) return; size_t lm = wcslen(mods), lp = wcslen(plug);
  if (!K32EnumProcessModules(GetCurrentProcess(), all, sizeof all, &n)) return; n = n > sizeof all ? 2048 : n / 8;
  for (DWORD i = 0; i < n; i++) { int k = 0; while (k < dones && done[k] != all[i]) k++; if (k < dones || all[i] == self || dones == 256) continue;
    if (!GetModuleFileNameW(all[i], p, MAX_PATH) || (_wcsnicmp(p, mods, lm) && _wcsnicmp(p, plug, lp))) continue;
    HMODULE hold; if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)all[i], &hold)) continue;   // it may be unloaded meanwhile
    void *old; done[dones++] = all[i]; if (patchImport(all[i], "K32GetModuleInformation", (void *)info, &old) || patchImport(all[i], "GetModuleInformation", (void *)info, &old)) { char u[MAX_PATH * 3]; if (WideCharToMultiByte(CP_UTF8, 0, wcsrchr(p, L'\\') + 1, -1, u, sizeof u, NULL, NULL)) say("size lookup: %s", u); }
    FreeLibrary(hold); } }
static DWORD WINAPI sweep(LPVOID x) { (void)x; for (int i = 0; i < 60; i++) { sizes(); Sleep(500); } return 0; }static DWORD WINAPI work(LPVOID x) { (void)x;
  WCHAR p[MAX_PATH]; openLog(); say("Native Mods Bridge 1.0.1, native game at %p", (void *)game);
  BYTE first = game[TICK]; if (first != 0x41) say("note: the script update was changed before us");
  int i; for (i = 0; i < 60000 && game[TICK] == 0x41; i++) Sleep(5); if (i == 60000) { say("Tequila never finished starting; nothing done"); return 0; }
  Sleep(250);
  SetEnvironmentVariableW(L"VISE_XINPUT_NO_BOOTSTRAP", NULL);
  BOOL vise = join(p, root, L"\\vise_core.dll") && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; vise = vise && join(p, root, L"\\xinput1_4.dll") && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
  // VISE's story save blobs would seem to work and lose the data (VISE #508). Without the import table it says
  // "not installed" instead, and mods fall back to their own file. The table is back once VISE is past that step.
  // VISE 1.2.0 and newer fixed #508 and do not look at the table for this, so there it changes nothing.
  IMAGE_DATA_DIRECTORY none = {0}, kept, *imp = &((IMAGE_NT_HEADERS64 *)(game + ((IMAGE_DOS_HEADER *)game)->e_lfanew))->OptionalHeader.DataDirectory[1]; kept = *imp;
  if (vise) { put(imp, &none, sizeof none); HMODULE m = LoadLibraryExW(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH); say("VISE: %s (%lu)", m ? "loaded" : "FAILED", m ? 0 : GetLastError());
    // Mods that use ViceHook look for it once they see the game: let it be there first.
    for (i = 0; m && i < 1200 && !GetModuleHandleW(L"ViceHook.dll"); i++) Sleep(50);
    put(imp, &kept, sizeof kept);
    say("ViceHook: %s", GetModuleHandleW(L"ViceHook.dll") ? "there" : "not there (VISE 1.0.1 or newer is needed)"); Sleep(500); }
  else say("VISE: not installed beside tequila.exe, left out");
  sizes(); HANDLE sw = CreateThread(NULL, 0, sweep, NULL, 0, NULL); if (sw) CloseHandle(sw);
  IMAGE_NT_HEADERS64 *nt = (void *)(game + ((IMAGE_DOS_HEADER *)game)->e_lfanew); DWORD v = ORIG_SIZE, e = ORIG_ENTRY;
  BOOL a = put(&nt->OptionalHeader.SizeOfImage, &v, 4), b = put(&nt->OptionalHeader.AddressOfEntryPoint, &e, 4); say("game shown with its original size: %d %d", a, b);
  achievements(); return 0; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { (void)r; if (why != DLL_PROCESS_ATTACH) return TRUE; self = h; DisableThreadLibraryCalls(h);
  WCHAR p[MAX_PATH]; DWORD n = GetModuleFileNameW(NULL, p, MAX_PATH); if (!n || n >= MAX_PATH) return TRUE; WCHAR *s = wcsrchr(p, L'\\'); if (!s) return TRUE; *s = 0; WCHAR *d = wcsrchr(p, L'\\'); if (!d || _wcsicmp(d, L"\\native")) return TRUE; *d = 0; wcscpy(root, p);
  game = (BYTE *)GetModuleHandleW(NULL); IMAGE_NT_HEADERS64 *nt = (void *)(game + ((IMAGE_DOS_HEADER *)game)->e_lfanew);
  if (nt->FileHeader.TimeDateStamp != STAMP || nt->OptionalHeader.SizeOfImage < ORIG_SIZE) { openLog(); say("Native Mods Bridge 1.0.1: this is not game build 1.0.2.1; nothing done"); if (lf) fclose(lf); lf = NULL; return TRUE; }
  HMODULE pin; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)h, &pin);
  n = GetModuleFileNameW(h, mods, MAX_PATH); if (!n || n >= MAX_PATH || !(s = wcsrchr(mods, L'\\'))) return TRUE; *s = 0; early();
  HANDLE th = CreateThread(NULL, 0, work, NULL, 0, NULL); if (th) CloseHandle(th); return TRUE; }

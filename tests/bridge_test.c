// gcc -std=gnu11 -fshort-wchar -Itests/stub tests/bridge_test.c -o /tmp/bridge_test && /tmp/bridge_test
// Runs the bridge's own code on Linux against a pretend Windows. Each case is its own process, so a crash is one failure.
#include "../native-mods-bridge.c"
#include <setjmp.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <ctype.h>
#define CHECK(x) do { if (!(x)) { printf("    line %d: %s\n", __LINE__, #x); fflush(stdout); _exit(1); } } while (0)

// ---- pretend Windows
static WCHAR selfPath[600], exePath[600], modPath[600], dataDir[600]; static BOOL logsThere = TRUE, achThere, achLoads, unloaded; static char logText[65536]; static size_t logLen;
static const char *json; static int stamp, naps, refs, protectWas; static DWORD wantRW; static BYTE *image; static jmp_buf out; static WCHAR env[8][2][64]; static int envs;
static void ascii(char *o, LPCWSTR w) { while ((*o++ = (char)*w++)) {} }
size_t wcslen(LPCWSTR s) { size_t n = 0; while (s[n]) n++; return n; }
WCHAR *wcscpy(WCHAR *d, LPCWSTR s) { memcpy(d, s, 2 * wcslen(s) + 2); return d; }
WCHAR *wcsrchr(LPCWSTR s, WCHAR c) { LPCWSTR r = NULL; for (; *s; s++) if (*s == c) r = s; return (WCHAR *)r; }
int _wcsnicmp(LPCWSTR a, LPCWSTR b, size_t n) { for (; n; n--, a++, b++) { int d = tolower(*a) - tolower(*b); if (d || !*a) return d; } return 0; }
int _wcsicmp(LPCWSTR a, LPCWSTR b) { return _wcsnicmp(a, b, (size_t)-1); }
// Like the real one: no terminator when it does not fit.
int _snwprintf(WCHAR *o, size_t cap, const WCHAR *f, ...) { va_list a; va_start(a, f); size_t n = 0; for (; *f; f++) { LPCWSTR s; WCHAR one[2] = {*f, 0}; if (*f == '%') { f += 2; s = va_arg(a, LPCWSTR); } else s = one;
    for (; *s; s++) { if (n == cap) { va_end(a); return -1; } o[n++] = *s; } } va_end(a); if (n < cap) o[n] = 0; return (int)n; }
FILE *_wfopen(LPCWSTR p, LPCWSTR m) { char n[2000]; (void)m; CHECK(wcslen(p) < MAX_PATH); ascii(n, p); if (!logsThere) return NULL; static char *buf; return open_memstream(&buf, &logLen); }
BOOL CreateDirectoryW(LPCWSTR p, void *s) { (void)p; (void)s; logsThere = TRUE; return TRUE; }
void GetLocalTime(SYSTEMTIME *t) { memset(t, 0, sizeof *t); }
int WideCharToMultiByte(unsigned c, DWORD f, LPCWSTR w, int n, char *o, int cap, void *d, void *u) { (void)c; (void)f; (void)n; (void)d; (void)u; int k = 0; for (;; w++) { unsigned v = *w; if (k + 3 > cap) return 0; if (v < 128) o[k++] = (char)v; else if (v < 2048) { o[k++] = (char)(192 | v >> 6); o[k++] = (char)(128 | (v & 63)); } else { o[k++] = (char)(224 | v >> 12); o[k++] = (char)(128 | (v >> 6 & 63)); o[k++] = (char)(128 | (v & 63)); } if (!v) return k; } }
SIZE_T VirtualQuery(LPCVOID a, PMEMORY_BASIC_INFORMATION i, SIZE_T n) { i->BaseAddress = (void *)a; i->Protect = (DWORD)protectWas; return n; }
BOOL VirtualProtect(void *a, SIZE_T n, DWORD p, DWORD *o) { (void)a; (void)n; if (!wantRW) wantRW = p; *o = (DWORD)protectWas; return TRUE; }
DWORD GetFileAttributesW(LPCWSTR p) { CHECK(wcslen(p) < MAX_PATH); return achThere ? 0 : INVALID_FILE_ATTRIBUTES; }
BOOL GetFileAttributesExW(LPCWSTR p, int l, void *o) { (void)l; CHECK(wcslen(p) < MAX_PATH); if (!json) return FALSE; ((WIN32_FILE_ATTRIBUTE_DATA *)o)->ftLastWriteTime = (FILETIME){(DWORD)stamp, 1}; return TRUE; }
LONG CompareFileTime(const FILETIME *a, const FILETIME *b) { return memcmp(a, b, sizeof *a); }
DWORD GetEnvironmentVariableW(LPCWSTR n, LPWSTR b, DWORD cap) { for (int i = 0; i < envs; i++) if (!_wcsicmp(env[i][0], n)) return 1; if (_wcsicmp(n, L"LARP_DATA_DIR") || !dataDir[0]) return 0; DWORD k = (DWORD)wcslen(dataDir); if (k >= cap) return k + 1; wcscpy(b, dataDir); return k; }
BOOL SetEnvironmentVariableW(LPCWSTR n, LPCWSTR v) { int i = 0; while (i < envs && _wcsicmp(env[i][0], n)) i++; if (v) { wcscpy(env[i][0], n); wcscpy(env[i][1], v); if (i == envs) envs++; } else if (i < envs) { envs--; memmove(env[i], env[envs], sizeof env[i]); } return TRUE; }
HMODULE GetModuleHandleW(LPCWSTR n) { return n ? NULL : (HMODULE)game; }
BOOL GetModuleHandleExW(DWORD f, LPCWSTR a, HMODULE *o) { (void)f; if (unloaded) return FALSE; refs++; *o = (HMODULE)a; return TRUE; }
BOOL FreeLibrary(HMODULE m) { (void)m; refs--; return TRUE; }
HMODULE LoadLibraryExW(LPCWSTR p, HANDLE h, DWORD f) { (void)h; (void)f; CHECK(wcslen(p) < MAX_PATH); return achLoads ? (HMODULE)image : NULL; }
DWORD GetModuleFileNameW(HMODULE m, LPWSTR b, DWORD cap) { LPCWSTR s = !m || (BYTE *)m == game ? exePath : (BYTE *)m == image ? modPath : selfPath; DWORD n = (DWORD)wcslen(s); if (n < cap) { wcscpy(b, s); return n; } memcpy(b, s, 2 * cap); b[cap - 1] = 0; return cap; }
LONG InterlockedExchange(volatile LONG *p, LONG v) { LONG o = *p; *p = v; return o; }
static void attachLate(void);
void Sleep(DWORD ms) { (void)ms; if (game && *(void **)(game + SLOT_STRING) == (void *)HCHttpCallRequestSetRequestBodyString) attachLate(); if (--naps <= 0) longjmp(out, 1); }
DWORD GetLastError(void) { return 126; }
BOOL DisableThreadLibraryCalls(HMODULE m) { (void)m; return TRUE; }
HANDLE CreateFileW(LPCWSTR a, DWORD b, DWORD c, void *d, DWORD e, DWORD f, HANDLE g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return (HANDLE)1; }
BOOL ReadFile(HANDLE h, void *b, DWORD n, DWORD *got, void *o) { (void)h; (void)o; *got = (DWORD)strlen(json); if (*got > n) *got = n; memcpy(b, json, *got); return TRUE; }
BOOL CloseHandle(HANDLE h) { (void)h; return TRUE; }
HANDLE GetCurrentProcess(void) { return (HANDLE)-1; }
HANDLE CreateThread(void *a, SIZE_T b, DWORD (*c)(LPVOID), void *d, DWORD e, void *f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return NULL; }
BOOL K32GetModuleInformation(HANDLE p, HMODULE m, MODULEINFO *i, DWORD n) { (void)p; (void)m; (void)n; i->SizeOfImage = 1; return TRUE; }
BOOL K32EnumProcessModules(HANDLE p, HMODULE *a, DWORD n, DWORD *need) { (void)p; (void)n; a[0] = (HMODULE)image; *need = 8; return TRUE; }

// ---- helpers
static BYTE *map(size_t n) { BYTE *p = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); CHECK(p != MAP_FAILED); return p; }
static IMAGE_NT_HEADERS64 *pe(BYTE *b, DWORD size) { memcpy(b, "MZ\x90\0\x03\0\0\0\x04\0\0\0\xff\xff\0\0\xb8", 17); ((IMAGE_DOS_HEADER *)b)->e_lfanew = 0x80; IMAGE_NT_HEADERS64 *nt = (void *)(b + 0x80); nt->Signature = 0x4550; nt->OptionalHeader.SizeOfImage = size; nt->OptionalHeader.NumberOfRvaAndSizes = 16; return nt; }
// One DLL importing one function. names = has the lookup table that some packers leave out.
static ULONGLONG *mod(const char *fn, BOOL names) { image = map(0x4000); IMAGE_NT_HEADERS64 *nt = pe(image, 0x4000); nt->OptionalHeader.DataDirectory[1] = (IMAGE_DATA_DIRECTORY){0x1000, 40};
  *(IMAGE_IMPORT_DESCRIPTOR *)(image + 0x1000) = (IMAGE_IMPORT_DESCRIPTOR){names ? 0x1100 : 0, 0, 0, 0x1300, 0x1200}; strcpy((char *)image + 0x1300, "KERNEL32.dll"); strcpy((char *)image + 0x1402, fn);
  *(ULONGLONG *)(image + 0x1100) = 0x1400; *(ULONGLONG *)(image + 0x1200) = 0x7FFB12345670ull; return (ULONGLONG *)(image + 0x1200); }
static void fill(WCHAR *o, int n, LPCWSTR end) { wcscpy(o, L"C:\\"); for (int i = 3; i < n - (int)wcslen(end); i++) o[i] = 'd'; wcscpy(o + n - wcslen(end), end); }
static char got[8][8192]; static int calls;
static long attached(void *c, const char *s) { (void)c; strcpy(got[calls++], s); return (long)0x80004001; }
static void gameMap(void) { game = map(0xB080000); pe(game, 0xB073000)->FileHeader.TimeDateStamp = STAMP; }
static void attachLate(void) { *(void **)(game + SLOT_STRING) = (void *)attached; }
// The hand-over loop, with the mod taking its slot during the first nap.
static void run(const char *j) { gameMap(); ach = (HMODULE)1; if (!dataDir[0]) wcscpy(dataDir, L"C:\\data"); json = j; stamp++; naps = 5; if (!setjmp(out)) achievements(); }

// ---- cases
static void no_imports(void) { mod("x", TRUE); ((IMAGE_NT_HEADERS64 *)(image + 0x80))->OptionalHeader.DataDirectory[1] = (IMAGE_DATA_DIRECTORY){0, 0}; void *o; CHECK(!patchImport((HMODULE)image, "GetModuleInformation", image, &o)); }
static void packed_no_names(void) { ULONGLONG *s = mod("K32GetModuleInformation", FALSE); void *o; CHECK(!patchImport((HMODULE)image, "K32GetModuleInformation", image, &o)); CHECK(*s == 0x7FFB12345670ull); }
static void normal_import(void) { ULONGLONG *s = mod("K32GetModuleInformation", TRUE); void *o; CHECK(patchImport((HMODULE)image, "K32GetModuleInformation", image, &o)); CHECK(*s == (ULONGLONG)image && (ULONGLONG)o == 0x7FFB12345670ull); }
static void exec_page_stays_exec(void) { ULONGLONG a = 0, b = 5; protectWas = PAGE_EXECUTE_READ; CHECK(put(&a, &b, 8) && a == 5); CHECK(wantRW == PAGE_EXECUTE_READWRITE); }
static void data_page_not_exec(void) { ULONGLONG a = 0, b = 5; protectWas = PAGE_READONLY; CHECK(put(&a, &b, 8) && a == 5); CHECK(wantRW == PAGE_READWRITE); }
static void sizesSetup(void) { mod("K32GetModuleInformation", TRUE); wcscpy(root, L"C:\\t"); wcscpy(mods, L"C:\\t\\mods"); wcscpy(modPath, L"C:\\t\\mods\\a.dll"); }
static void sizes_holds_module(void) { sizesSetup(); sizes(); CHECK(*(void **)(image + 0x1200) == (void *)info); CHECK(refs == 0); }
static void sizes_skips_unloaded(void) { sizesSetup(); unloaded = TRUE; sizes(); CHECK(*(ULONGLONG *)(image + 0x1200) == 0x7FFB12345670ull); }
static void long_log_path(void) { gameMap(); fill(root, 246, L"\\x"); naps = 1; if (!setjmp(out)) work(NULL); }
static void long_mods_path(void) { fill(mods, 258, L"\\mods"); achThere = achLoads = FALSE; early(); }
static void long_data_dir(void) { fill(dataDir, 400, L"\\x"); run(NULL); CHECK(naps == 4); }
static void missing_logs_folder(void) { gameMap(); wcscpy(root, L"C:\\t"); logsThere = FALSE; naps = 1; if (!setjmp(out)) work(NULL); CHECK(lf); }
static void other_build_says_so(void) { gameMap(); ((IMAGE_NT_HEADERS64 *)(game + 0x80))->FileHeader.TimeDateStamp = 1; wcscpy(exePath, L"C:\\t\\native\\game.exe"); wcscpy(selfPath, L"C:\\t\\mods\\b.dll"); CHECK(DllMain((HMODULE)1, 1, NULL)); CHECK(lf || logLen); CHECK(((IMAGE_NT_HEADERS64 *)(game + 0x80))->OptionalHeader.SizeOfImage == 0xB073000); }
static void failed_mod_keeps_popups(void) { wcscpy(mods, L"C:\\t\\mods"); mod("x", TRUE); achThere = TRUE; achLoads = FALSE; early(); CHECK(envs == 0); }
static void loaded_mod_sets_env(void) { wcscpy(mods, L"C:\\t\\mods"); mod("x", TRUE); achThere = achLoads = TRUE; early(); CHECK(envs == 3); }
#define PASSED(j, want) do { run(j); CHECK(calls == 1); CHECK(!strcmp(strchr(got[0], '['), want)); } while (0)
static void progress_keys(void) { PASSED("{\"entries\":{\"5\":{\"percent\":10},\"6\":{\"t\":{\"a\":1},\"percent\":100}}}", "[{\"id\":\"5\",\"percentComplete\":10},{\"id\":\"6\",\"percentComplete\":100}]}"); }
static void progress_list(void) { PASSED("{\"entries\":[{\"id\":\"5\",\"percent\":10},{\"id\":\"6\",\"percent\":100}]}", "[{\"id\":\"5\",\"percentComplete\":10},{\"id\":\"6\",\"percentComplete\":100}]}"); }
static void progress_not_borrowed(void) { PASSED("{\"entries\":{\"5\":{\"seen\":true},\"6\":{\"percent\":100}}}", "[{\"id\":\"6\",\"percentComplete\":100}]}"); }
static void progress_not_borrowed_plain(void) { PASSED("{\"entries\":{\"5\":true,\"7\":\"8\",\"6\":{\"percent\":100}}}", "[{\"id\":\"6\",\"percentComplete\":100}]}"); }
static void progress_cut_short(void) { PASSED("{\"entries\":{\"5\":{\"percent\":10},\"6\":{\"percent\":1", "[{\"id\":\"5\",\"percentComplete\":10}]}"); }
static void progress_junk(void) { run("{\"entries\":{\"99999999999999999999\":{\"percent\":5},\"-1\":{\"percent\":5},\"\":\"\\\"\",\"7\":{\"percent\":101}}}"); CHECK(!calls); }

static const struct { const char *n; void (*f)(void); } T[] = {
#define C(x) {#x, x}
  C(no_imports), C(packed_no_names), C(normal_import), C(exec_page_stays_exec), C(data_page_not_exec), C(sizes_holds_module), C(sizes_skips_unloaded), C(long_log_path), C(long_mods_path), C(long_data_dir),
  C(missing_logs_folder), C(other_build_says_so), C(failed_mod_keeps_popups), C(loaded_mod_sets_env), C(progress_keys), C(progress_list), C(progress_not_borrowed), C(progress_not_borrowed_plain), C(progress_cut_short), C(progress_junk) };
int main(void) { int bad = 0, n = sizeof T / sizeof *T; for (int i = 0; i < n; i++) { fflush(stdout); pid_t p = fork(); if (!p) { alarm(10); T[i].f(); fflush(stdout); _exit(0); } int s; waitpid(p, &s, 0);
    if (WIFSIGNALED(s)) printf("    signal %d\n", WTERMSIG(s)); printf("%s %s\n", s ? "FAIL" : "ok  ", T[i].n); bad += !!s; } printf("%d of %d passed\n", n - bad, n); return !!bad; }

/*
 * SFPACK32 safeguarded Spitfire v3.7 deleted-message packer.
 *
 * Public-beta build for the SFPACK32 preservation project.
 *
 * Design goals for this milestone:
 *   - C source, 32-bit Win32 console target.
 *   - Windows XP SP2 compatible API surface.
 *   - No CRT or external runtime dependency in the Windows build.
 *   - Preview mode remains read-only.
 *   - Write mode requires an explicit /WRITE command-line opt-in.
 *   - Backups, .NEW staging, validation, commit verification, and rollback.
 *   - Explicit little-endian parsing; no packed binary structs.
 */

#define SFPACK32_VERSION "0.6.0-beta1"
#define SFPACK32_TITLE   "SFPACK32 0.6.0-beta1 - Safeguarded Spitfire Message Packer"

#define SF_MAX_PATH 512
#define SF_MAX_ARGS 64
#define SF_CMDLINE_MAX 4096
#define SF_MAX_CONF 999

#define PTR_RECORD_SIZE 256u
#define IDX_RECORD_SIZE 16u
#define DAT_RECORD_SIZE 128u
#define MCONF_RECORD_SIZE 128u
#define WHOSON_RECORD_SIZE 6u
#define WHOSON_RECORD_COUNT 255u
#define WHOSON_SCAN_SIZE (WHOSON_RECORD_SIZE * WHOSON_RECORD_COUNT)
#define WHOSON_LIVE_FILE_SIZE (WHOSON_SCAN_SIZE + WHOSON_RECORD_SIZE)
#define SNAPSHOT_CHUNK_SIZE 32768u
#define SF_TESTCOPY_MARKER "SFPACK32_TESTCOPY.OK"
#define SF_BACKUP_ROOT "SFPACK32-BACKUPS"
#define SF_MOVEFILE_REPLACE_EXISTING 0x00000001u
#define SF_MOVEFILE_WRITE_THROUGH 0x00000008u

#define PTR_OFF_FROM_LEN 18u
#define PTR_OFF_FROM 19u
#define PTR_OFF_TO_LEN 49u
#define PTR_OFF_TO 50u
#define PTR_OFF_SUBJ_LEN 111u
#define PTR_OFF_SUBJ 112u
#define PTR_OFF_THREAD_MSG 155u
#define PTR_OFF_THREAD_START 156u
#define PTR_OFF_DELETED 158u
#define PTR_OFF_WHERE 160u
#define PTR_OFF_NUM_RECORDS 162u
#define PTR_OFF_MSG_NUMBER 166u
#define PTR_OFF_ORG_MSG_NUMBER 170u

/* ---------- Fixed-width local types ---------- */

typedef unsigned char sf_u8;
typedef unsigned short sf_u16;
typedef unsigned int sf_u32;
typedef signed short sf_s16;
typedef signed int sf_s32;
typedef unsigned long long sf_u64;
typedef int sf_bool;

#define SF_TRUE 1
#define SF_FALSE 0

static sf_bool g_verbose = SF_FALSE;

/* ---------- Platform layer ---------- */

#ifdef _WIN32

#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
#endif
#ifndef __cdecl
#define __cdecl __attribute__((cdecl))
#endif
#ifndef __declspec
#define __declspec(x) __attribute__((x))
#endif

#define DLLIMPORT __declspec(dllimport)

typedef void *SF_HANDLE;
typedef unsigned long SF_DWORD;
typedef signed long SF_LONG;
typedef int SF_BOOL;
typedef struct { SF_DWORD low; SF_DWORD high; } SF_FILETIME;
typedef struct {
    sf_u16 wYear;
    sf_u16 wMonth;
    sf_u16 wDayOfWeek;
    sf_u16 wDay;
    sf_u16 wHour;
    sf_u16 wMinute;
    sf_u16 wSecond;
    sf_u16 wMilliseconds;
} SF_SYSTEMTIME;
typedef struct {
    SF_DWORD dwFileAttributes;
    SF_FILETIME ftCreationTime;
    SF_FILETIME ftLastAccessTime;
    SF_FILETIME ftLastWriteTime;
    SF_DWORD nFileSizeHigh;
    SF_DWORD nFileSizeLow;
    SF_DWORD dwReserved0;
    SF_DWORD dwReserved1;
    char cFileName[260];
    char cAlternateFileName[14];
} SF_FIND_DATAA;
typedef struct {
    SF_DWORD dwSize;
    SF_DWORD cntUsage;
    SF_DWORD th32ProcessID;
    sf_u32 th32DefaultHeapID;
    SF_DWORD th32ModuleID;
    SF_DWORD cntThreads;
    SF_DWORD th32ParentProcessID;
    SF_LONG pcPriClassBase;
    SF_DWORD dwFlags;
    char szExeFile[260];
} SF_PROCESSENTRY32A;
typedef struct { sf_s16 X; sf_s16 Y; } SF_COORD;
typedef struct { sf_s16 Left; sf_s16 Top; sf_s16 Right; sf_s16 Bottom; } SF_SMALL_RECT;
typedef struct {
    SF_COORD dwSize;
    SF_COORD dwCursorPosition;
    sf_u16 wAttributes;
    SF_SMALL_RECT srWindow;
    SF_COORD dwMaximumWindowSize;
} SF_CONSOLE_SCREEN_BUFFER_INFO;
typedef struct {
    SF_BOOL bKeyDown;
    sf_u16 wRepeatCount;
    sf_u16 wVirtualKeyCode;
    sf_u16 wVirtualScanCode;
    union { sf_u16 UnicodeChar; char AsciiChar; } uChar;
    SF_DWORD dwControlKeyState;
} SF_KEY_EVENT_RECORD;
typedef struct {
    sf_u16 EventType;
    sf_u16 Padding;
    union { SF_KEY_EVENT_RECORD KeyEvent; sf_u8 Raw[16]; } Event;
} SF_INPUT_RECORD;
typedef SF_BOOL (__stdcall *SF_HANDLER_ROUTINE)(SF_DWORD);

typedef struct { SF_HANDLE h; } sf_file;

DLLIMPORT SF_HANDLE __stdcall GetStdHandle(SF_DWORD);
DLLIMPORT SF_BOOL __stdcall WriteFile(SF_HANDLE, const void *, SF_DWORD, SF_DWORD *, void *);
DLLIMPORT char * __stdcall GetCommandLineA(void);
DLLIMPORT void __stdcall ExitProcess(SF_DWORD);
DLLIMPORT SF_HANDLE __stdcall GetProcessHeap(void);
DLLIMPORT void * __stdcall HeapAlloc(SF_HANDLE, SF_DWORD, sf_u32);
DLLIMPORT SF_BOOL __stdcall HeapFree(SF_HANDLE, SF_DWORD, void *);
DLLIMPORT SF_HANDLE __stdcall CreateFileA(const char *, SF_DWORD, SF_DWORD, void *, SF_DWORD, SF_DWORD, SF_HANDLE);
DLLIMPORT SF_DWORD __stdcall GetFileSize(SF_HANDLE, SF_DWORD *);
DLLIMPORT SF_BOOL __stdcall ReadFile(SF_HANDLE, void *, SF_DWORD, SF_DWORD *, void *);
DLLIMPORT SF_DWORD __stdcall SetFilePointer(SF_HANDLE, long, long *, SF_DWORD);
DLLIMPORT SF_BOOL __stdcall CloseHandle(SF_HANDLE);
DLLIMPORT SF_DWORD __stdcall GetFileAttributesA(const char *);
DLLIMPORT SF_HANDLE __stdcall FindFirstFileA(const char *, SF_FIND_DATAA *);
DLLIMPORT SF_BOOL __stdcall FindNextFileA(SF_HANDLE, SF_FIND_DATAA *);
DLLIMPORT SF_BOOL __stdcall FindClose(SF_HANDLE);
DLLIMPORT SF_DWORD __stdcall GetCurrentDirectoryA(SF_DWORD, char *);
DLLIMPORT SF_DWORD __stdcall GetLastError(void);
DLLIMPORT void __stdcall SetLastError(SF_DWORD);
DLLIMPORT void __stdcall GetLocalTime(SF_SYSTEMTIME *);
DLLIMPORT SF_HANDLE __stdcall CreateToolhelp32Snapshot(SF_DWORD, SF_DWORD);
DLLIMPORT SF_BOOL __stdcall Process32First(SF_HANDLE, SF_PROCESSENTRY32A *);
DLLIMPORT SF_BOOL __stdcall Process32Next(SF_HANDLE, SF_PROCESSENTRY32A *);
DLLIMPORT SF_BOOL __stdcall CreateDirectoryA(const char *, void *);
DLLIMPORT SF_BOOL __stdcall DeleteFileA(const char *);
DLLIMPORT SF_BOOL __stdcall MoveFileExA(const char *, const char *, SF_DWORD);
DLLIMPORT SF_BOOL __stdcall FlushFileBuffers(SF_HANDLE);
DLLIMPORT SF_BOOL __stdcall GetConsoleMode(SF_HANDLE, SF_DWORD *);
DLLIMPORT SF_BOOL __stdcall GetConsoleScreenBufferInfo(SF_HANDLE, SF_CONSOLE_SCREEN_BUFFER_INFO *);
DLLIMPORT SF_BOOL __stdcall ReadConsoleInputA(SF_HANDLE, SF_INPUT_RECORD *, SF_DWORD, SF_DWORD *);
DLLIMPORT SF_BOOL __stdcall SetConsoleCtrlHandler(SF_HANDLER_ROUTINE, SF_BOOL);

#define SF_INVALID_HANDLE ((SF_HANDLE)(-1))
#define SF_INVALID_ATTR 0xFFFFFFFFu
#define SF_FILE_ATTRIBUTE_DIRECTORY 0x10u
#define SF_GENERIC_READ 0x80000000u
#define SF_GENERIC_WRITE 0x40000000u
#define SF_FILE_SHARE_READ 0x00000001u
#define SF_FILE_SHARE_WRITE 0x00000002u
#define SF_FILE_SHARE_DELETE 0x00000004u
#define SF_CREATE_ALWAYS 2u
#define SF_CREATE_NEW 1u
#define SF_OPEN_EXISTING 3u
#define SF_OPEN_ALWAYS 4u
#define SF_FILE_ATTRIBUTE_NORMAL 0x80u
#define SF_FILE_BEGIN 0u
#define SF_FILE_END 2u
#define SF_STD_OUTPUT_HANDLE ((SF_DWORD)-11)
#define SF_STD_INPUT_HANDLE ((SF_DWORD)-10)
#define SF_HEAP_ZERO_MEMORY 0x00000008u
#define SF_TH32CS_SNAPPROCESS 0x00000002u
#define SF_KEY_EVENT 0x0001u
#define SF_VK_ESCAPE 0x001Bu
#define SF_VK_SHIFT 0x0010u
#define SF_VK_CONTROL 0x0011u
#define SF_VK_MENU 0x0012u

static SF_HANDLE g_log_handle = SF_INVALID_HANDLE;
static SF_HANDLE g_run_lock_handle = SF_INVALID_HANDLE;
static volatile sf_bool g_run_lock_owned = SF_FALSE;
static char g_run_lock_path[SF_MAX_PATH];

static void plat_write_raw(const char *s, sf_u32 n)
{
    SF_DWORD wrote = 0;
    SF_HANDLE out = GetStdHandle(SF_STD_OUTPUT_HANDLE);
    if (out != SF_INVALID_HANDLE && out != (SF_HANDLE)0 && n != 0)
        (void)WriteFile(out, s, n, &wrote, (void *)0);
    if (g_log_handle != SF_INVALID_HANDLE && n != 0) {
        wrote = 0;
        (void)WriteFile(g_log_handle, s, n, &wrote, (void *)0);
    }
}

static sf_bool plat_log_open(const char *path)
{
    SF_DWORD pos;
    SetLastError(0);
    g_log_handle = CreateFileA(path, SF_GENERIC_WRITE, SF_FILE_SHARE_READ,
        (void *)0, SF_OPEN_ALWAYS, SF_FILE_ATTRIBUTE_NORMAL, (SF_HANDLE)0);
    if (g_log_handle == SF_INVALID_HANDLE) return SF_FALSE;
    pos = SetFilePointer(g_log_handle, 0, (long *)0, SF_FILE_END);
    if (pos == 0xFFFFFFFFu && GetLastError() != 0) {
        (void)CloseHandle(g_log_handle);
        g_log_handle = SF_INVALID_HANDLE;
        return SF_FALSE;
    }
    return SF_TRUE;
}

static void plat_get_local_time(sf_u16 *year, sf_u16 *month, sf_u16 *day,
                                sf_u16 *hour, sf_u16 *minute, sf_u16 *second)
{
    SF_SYSTEMTIME st;
    GetLocalTime(&st);
    *year = st.wYear; *month = st.wMonth; *day = st.wDay;
    *hour = st.wHour; *minute = st.wMinute; *second = st.wSecond;
}

static void plat_log_close(void)
{
    if (g_log_handle != SF_INVALID_HANDLE) (void)CloseHandle(g_log_handle);
    g_log_handle = SF_INVALID_HANDLE;
}

static SF_BOOL __stdcall plat_console_ctrl_handler(SF_DWORD event_type)
{
    (void)event_type;
    if (g_run_lock_owned) {
        SF_HANDLE h = g_run_lock_handle;
        g_run_lock_handle = SF_INVALID_HANDLE;
        if (h != SF_INVALID_HANDLE && h != (SF_HANDLE)0) (void)CloseHandle(h);
        if (g_run_lock_path[0]) (void)DeleteFileA(g_run_lock_path);
        g_run_lock_owned = SF_FALSE;
        g_run_lock_path[0] = 0;
    }
    return SF_FALSE;
}

static void plat_install_interrupt_cleanup(void)
{
    (void)SetConsoleCtrlHandler(plat_console_ctrl_handler, SF_TRUE);
}

static sf_bool plat_run_lock_acquire(const char *path)
{
    static const char lock_text[] =
        "SFPACK32 " SFPACK32_VERSION " active - shared message-base lock\r\n";
    SF_HANDLE h;
    SF_DWORD wrote = 0;
    sf_u32 i = 0;
    if (g_run_lock_owned) return SF_FALSE;
    while (path[i] && i + 1u < SF_MAX_PATH) { g_run_lock_path[i] = path[i]; ++i; }
    if (path[i]) { g_run_lock_path[0] = 0; return SF_FALSE; }
    g_run_lock_path[i] = 0;
    h = CreateFileA(path, SF_GENERIC_WRITE, 0, (void *)0, SF_CREATE_NEW,
                    SF_FILE_ATTRIBUTE_NORMAL, (SF_HANDLE)0);
    if (h == SF_INVALID_HANDLE) { g_run_lock_path[0] = 0; return SF_FALSE; }
    g_run_lock_handle = h;
    g_run_lock_owned = SF_TRUE;
    if (!WriteFile(h, lock_text, (SF_DWORD)(sizeof(lock_text) - 1u), &wrote, (void *)0) ||
        wrote != (SF_DWORD)(sizeof(lock_text) - 1u) || !FlushFileBuffers(h)) {
        (void)CloseHandle(h);
        (void)DeleteFileA(path);
        g_run_lock_handle = SF_INVALID_HANDLE;
        g_run_lock_owned = SF_FALSE;
        g_run_lock_path[0] = 0;
        return SF_FALSE;
    }
    return SF_TRUE;
}

static sf_bool plat_run_lock_is_owned(void)
{
    return g_run_lock_owned;
}

static const char *plat_run_lock_owned_path(void)
{
    return g_run_lock_path;
}

static sf_bool plat_run_lock_release(void)
{
    sf_bool ok = SF_TRUE;
    SF_HANDLE h;
    if (!g_run_lock_owned) return SF_TRUE;
    h = g_run_lock_handle;
    g_run_lock_handle = SF_INVALID_HANDLE;
    if (h != SF_INVALID_HANDLE && h != (SF_HANDLE)0 && !CloseHandle(h)) ok = SF_FALSE;
    if (g_run_lock_path[0] && !DeleteFileA(g_run_lock_path)) ok = SF_FALSE;
    g_run_lock_owned = SF_FALSE;
    g_run_lock_path[0] = 0;
    return ok;
}

static sf_bool plat_help_console_info(sf_u32 *rows, sf_u32 *cols)
{
    SF_HANDLE in = GetStdHandle(SF_STD_INPUT_HANDLE);
    SF_HANDLE out = GetStdHandle(SF_STD_OUTPUT_HANDLE);
    SF_DWORD mode;
    SF_CONSOLE_SCREEN_BUFFER_INFO info;
    if (in == SF_INVALID_HANDLE || in == (SF_HANDLE)0 ||
        out == SF_INVALID_HANDLE || out == (SF_HANDLE)0) return SF_FALSE;
    if (!GetConsoleMode(in, &mode) || !GetConsoleMode(out, &mode)) return SF_FALSE;
    if (!GetConsoleScreenBufferInfo(out, &info)) return SF_FALSE;
    if (info.srWindow.Bottom < info.srWindow.Top || info.srWindow.Right < info.srWindow.Left)
        return SF_FALSE;
    *rows = (sf_u32)((sf_s32)info.srWindow.Bottom - (sf_s32)info.srWindow.Top + 1);
    *cols = (sf_u32)((sf_s32)info.srWindow.Right - (sf_s32)info.srWindow.Left + 1);
    return *rows >= 4u && *cols >= 20u;
}

static sf_bool plat_help_read_quit_key(void)
{
    SF_HANDLE in = GetStdHandle(SF_STD_INPUT_HANDLE);
    SF_INPUT_RECORD rec;
    SF_DWORD got = 0;
    for (;;) {
        sf_u16 vk;
        char ch;
        if (!ReadConsoleInputA(in, &rec, 1u, &got) || got != 1u) return SF_FALSE;
        if (rec.EventType != SF_KEY_EVENT || !rec.Event.KeyEvent.bKeyDown) continue;
        vk = rec.Event.KeyEvent.wVirtualKeyCode;
        if (vk == SF_VK_SHIFT || vk == SF_VK_CONTROL || vk == SF_VK_MENU) continue;
        ch = rec.Event.KeyEvent.uChar.AsciiChar;
        return vk == SF_VK_ESCAPE || ch == 'q' || ch == 'Q';
    }
}

static void *plat_alloc(sf_u32 n)
{
    if (n == 0) n = 1;
    return HeapAlloc(GetProcessHeap(), SF_HEAP_ZERO_MEMORY, n);
}

static void plat_free(void *p)
{
    if (p) (void)HeapFree(GetProcessHeap(), 0, p);
}

static sf_bool plat_get_cwd(char *buf, sf_u32 cap)
{
    SF_DWORD n = GetCurrentDirectoryA(cap, buf);
    return n > 0 && n < cap;
}

static sf_bool plat_is_dir(const char *path)
{
    SF_DWORD a = GetFileAttributesA(path);
    return a != SF_INVALID_ATTR && (a & SF_FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static sf_bool plat_is_file(const char *path)
{
    SF_DWORD a = GetFileAttributesA(path);
    return a != SF_INVALID_ATTR && (a & SF_FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static sf_bool plat_file_open(sf_file *f, const char *path)
{
    f->h = CreateFileA(path, SF_GENERIC_READ,
        SF_FILE_SHARE_READ | SF_FILE_SHARE_WRITE | SF_FILE_SHARE_DELETE,
        (void *)0, SF_OPEN_EXISTING, SF_FILE_ATTRIBUTE_NORMAL, (SF_HANDLE)0);
    return f->h != SF_INVALID_HANDLE;
}

static sf_bool plat_file_create(sf_file *f, const char *path)
{
    f->h = CreateFileA(path, SF_GENERIC_WRITE, 0, (void *)0, SF_CREATE_ALWAYS,
        SF_FILE_ATTRIBUTE_NORMAL, (SF_HANDLE)0);
    return f->h != SF_INVALID_HANDLE;
}

static sf_bool plat_file_write(sf_file *f, const void *buf, sf_u32 n)
{
    SF_DWORD wrote = 0;
    return WriteFile(f->h, buf, n, &wrote, (void *)0) && wrote == n;
}

static sf_bool plat_file_flush(sf_file *f)
{
    return FlushFileBuffers(f->h) ? SF_TRUE : SF_FALSE;
}

static sf_bool plat_create_dir(const char *path)
{
    if (plat_is_dir(path)) return SF_TRUE;
    return CreateDirectoryA(path, (void *)0) ? SF_TRUE : SF_FALSE;
}

static sf_bool plat_delete_file(const char *path)
{
    if (!plat_is_file(path)) return SF_TRUE;
    return DeleteFileA(path) ? SF_TRUE : SF_FALSE;
}

static sf_bool plat_replace_file(const char *src, const char *dst)
{
    return MoveFileExA(src, dst, SF_MOVEFILE_REPLACE_EXISTING | SF_MOVEFILE_WRITE_THROUGH) ? SF_TRUE : SF_FALSE;
}

static sf_bool plat_file_size(sf_file *f, sf_u64 *size)
{
    SF_DWORD hi = 0;
    SF_DWORD lo;
    SetLastError(0);
    lo = GetFileSize(f->h, &hi);
    if (lo == 0xFFFFFFFFu && GetLastError() != 0) return SF_FALSE;
    *size = ((sf_u64)hi << 32) | (sf_u64)lo;
    return SF_TRUE;
}

static sf_bool plat_file_seek(sf_file *f, sf_u64 offset)
{
    long hi = (long)(offset >> 32);
    SF_DWORD lo;
    SetLastError(0);
    lo = SetFilePointer(f->h, (long)(sf_u32)offset, &hi, SF_FILE_BEGIN);
    return !(lo == 0xFFFFFFFFu && GetLastError() != 0);
}

static sf_bool plat_file_read(sf_file *f, void *buf, sf_u32 n)
{
    SF_DWORD got = 0;
    return ReadFile(f->h, buf, n, &got, (void *)0) && got == n;
}

static sf_bool plat_file_read_some(sf_file *f, void *buf, sf_u32 cap, sf_u32 *got_out)
{
    SF_DWORD got = 0;
    if (!ReadFile(f->h, buf, cap, &got, (void *)0)) return SF_FALSE;
    *got_out = (sf_u32)got;
    return SF_TRUE;
}

static void plat_file_close(sf_file *f)
{
    if (f->h != SF_INVALID_HANDLE) (void)CloseHandle(f->h);
    f->h = SF_INVALID_HANDLE;
}

static sf_bool plat_process_query(const char *exe_name, sf_bool *running)
{
    SF_HANDLE snap;
    SF_PROCESSENTRY32A pe;
    sf_u32 i;
    *running = SF_FALSE;
    snap = CreateToolhelp32Snapshot(SF_TH32CS_SNAPPROCESS, 0);
    if (snap == SF_INVALID_HANDLE) return SF_FALSE;
    for (i = 0; i < (sf_u32)sizeof(pe); ++i) ((sf_u8 *)&pe)[i] = 0;
    pe.dwSize = (SF_DWORD)sizeof(pe);
    if (!Process32First(snap, &pe)) { (void)CloseHandle(snap); return SF_FALSE; }
    do {
        const char *a = pe.szExeFile;
        const char *b = exe_name;
        while (*a && *b) {
            char ca = *a, cb = *b;
            if (ca >= 'a' && ca <= 'z') ca = (char)(ca - ('a' - 'A'));
            if (cb >= 'a' && cb <= 'z') cb = (char)(cb - ('a' - 'A'));
            if (ca != cb) break;
            ++a; ++b;
        }
        if (*a == 0 && *b == 0) { *running = SF_TRUE; break; }
    } while (Process32Next(snap, &pe));
    (void)CloseHandle(snap);
    return SF_TRUE;
}

#else

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
#include <fcntl.h>
#include <signal.h>

typedef struct { FILE *fp; } sf_file;
static FILE *g_log_fp = NULL;
static int g_run_lock_fd = -1;
static volatile sig_atomic_t g_run_lock_owned = 0;
static char g_run_lock_path[SF_MAX_PATH];

static void plat_write_raw(const char *s, sf_u32 n) {
    (void)fwrite(s, 1, n, stdout);
    if (g_log_fp) (void)fwrite(s, 1, n, g_log_fp);
}
static sf_bool plat_log_open(const char *path) { g_log_fp = fopen(path, "ab"); return g_log_fp != NULL; }
static void plat_log_close(void) { if (g_log_fp) fclose(g_log_fp); g_log_fp = NULL; }
static void *plat_alloc(sf_u32 n) { return calloc(1, n ? n : 1); }
static void plat_free(void *p) { free(p); }
static sf_bool plat_get_cwd(char *buf, sf_u32 cap) { return getcwd(buf, cap) != NULL; }
static sf_bool plat_is_dir(const char *path) { struct stat st; return stat(path, &st) == 0 && S_ISDIR(st.st_mode); }
static sf_bool plat_is_file(const char *path) { struct stat st; return stat(path, &st) == 0 && S_ISREG(st.st_mode); }
static sf_bool plat_file_open(sf_file *f, const char *path) { f->fp = fopen(path, "rb"); return f->fp != NULL; }
static sf_bool plat_file_create(sf_file *f, const char *path) { f->fp = fopen(path, "wb"); return f->fp != NULL; }
static sf_bool plat_file_write(sf_file *f, const void *buf, sf_u32 n) { return fwrite(buf, 1, n, f->fp) == n; }
static sf_bool plat_file_flush(sf_file *f) { return fflush(f->fp) == 0; }
static sf_bool plat_create_dir(const char *path) { return mkdir(path, 0777) == 0 || plat_is_dir(path); }
static sf_bool plat_delete_file(const char *path) { return !plat_is_file(path) || remove(path) == 0; }
static sf_bool plat_replace_file(const char *src, const char *dst) { if (plat_is_file(dst) && remove(dst) != 0) return SF_FALSE; return rename(src, dst) == 0; }
static sf_bool plat_file_size(sf_file *f, sf_u64 *size) {
    long p;
    if (fseek(f->fp, 0, SEEK_END) != 0) return SF_FALSE;
    p = ftell(f->fp);
    if (p < 0 || fseek(f->fp, 0, SEEK_SET) != 0) return SF_FALSE;
    *size = (sf_u64)(unsigned long)p;
    return SF_TRUE;
}
static sf_bool plat_file_seek(sf_file *f, sf_u64 offset) {
    if (offset > 0x7fffffffu) return SF_FALSE;
    return fseek(f->fp, (long)offset, SEEK_SET) == 0;
}
static sf_bool plat_file_read(sf_file *f, void *buf, sf_u32 n) { return fread(buf, 1, n, f->fp) == n; }
static sf_bool plat_file_read_some(sf_file *f, void *buf, sf_u32 cap, sf_u32 *got_out) {
    size_t n = fread(buf, 1, cap, f->fp);
    if (n == 0 && ferror(f->fp)) return SF_FALSE;
    *got_out = (sf_u32)n;
    return SF_TRUE;
}
static void plat_file_close(sf_file *f) { if (f->fp) fclose(f->fp); f->fp = NULL; }
static sf_bool plat_process_query(const char *exe_name, sf_bool *running) { (void)exe_name; *running = SF_FALSE; return SF_TRUE; }
static void plat_get_local_time(sf_u16 *year, sf_u16 *month, sf_u16 *day,
                                sf_u16 *hour, sf_u16 *minute, sf_u16 *second)
{
    time_t now = time(NULL);
    struct tm *tmv = localtime(&now);
    if (!tmv) { *year = *month = *day = *hour = *minute = *second = 0; return; }
    *year = (sf_u16)(tmv->tm_year + 1900); *month = (sf_u16)(tmv->tm_mon + 1);
    *day = (sf_u16)tmv->tm_mday; *hour = (sf_u16)tmv->tm_hour;
    *minute = (sf_u16)tmv->tm_min; *second = (sf_u16)tmv->tm_sec;
}

static void plat_signal_cleanup(int sig)
{
    if (g_run_lock_owned) {
        if (g_run_lock_fd >= 0) close(g_run_lock_fd);
        if (g_run_lock_path[0]) unlink(g_run_lock_path);
    }
    _exit(128 + sig);
}

static void plat_install_interrupt_cleanup(void)
{
    (void)signal(SIGINT, plat_signal_cleanup);
    (void)signal(SIGTERM, plat_signal_cleanup);
}

static sf_bool plat_run_lock_acquire(const char *path)
{
    static const char lock_text[] =
        "SFPACK32 " SFPACK32_VERSION " active - shared message-base lock\n";
    sf_u32 i = 0;
    ssize_t wrote;
    int fd;
    if (g_run_lock_owned) return SF_FALSE;
    while (path[i] && i + 1u < SF_MAX_PATH) { g_run_lock_path[i] = path[i]; ++i; }
    if (path[i]) { g_run_lock_path[0] = 0; return SF_FALSE; }
    g_run_lock_path[i] = 0;
    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0) { g_run_lock_path[0] = 0; return SF_FALSE; }
    g_run_lock_fd = fd;
    g_run_lock_owned = 1;
    wrote = write(fd, lock_text, sizeof(lock_text) - 1u);
    if (wrote != (ssize_t)(sizeof(lock_text) - 1u) || fsync(fd) != 0) {
        close(fd);
        unlink(path);
        g_run_lock_fd = -1;
        g_run_lock_owned = 0;
        g_run_lock_path[0] = 0;
        return SF_FALSE;
    }
    return SF_TRUE;
}

static sf_bool plat_run_lock_is_owned(void)
{
    return g_run_lock_owned ? SF_TRUE : SF_FALSE;
}

static const char *plat_run_lock_owned_path(void)
{
    return g_run_lock_path;
}

static sf_bool plat_run_lock_release(void)
{
    sf_bool ok = SF_TRUE;
    if (!g_run_lock_owned) return SF_TRUE;
    if (g_run_lock_fd >= 0 && close(g_run_lock_fd) != 0) ok = SF_FALSE;
    g_run_lock_fd = -1;
    if (g_run_lock_path[0] && unlink(g_run_lock_path) != 0) ok = SF_FALSE;
    g_run_lock_owned = 0;
    g_run_lock_path[0] = 0;
    return ok;
}

static sf_bool plat_help_console_info(sf_u32 *rows, sf_u32 *cols)
{
    (void)rows; (void)cols;
    return SF_FALSE;
}

static sf_bool plat_help_read_quit_key(void)
{
    return SF_FALSE;
}

#endif

/* ---------- Safe string/output helpers ---------- */

static sf_u32 s_len(const char *s)
{
    sf_u32 n = 0;
    if (!s) return 0;
    while (s[n]) ++n;
    return n;
}

static char s_upper(char c)
{
    if (c >= 'a' && c <= 'z') return (char)(c - ('a' - 'A'));
    return c;
}

static sf_bool s_eq_ci(const char *a, const char *b)
{
    sf_u32 i = 0;
    while (a[i] && b[i]) {
        if (s_upper(a[i]) != s_upper(b[i])) return SF_FALSE;
        ++i;
    }
    return a[i] == 0 && b[i] == 0;
}

static sf_bool s_starts_ci(const char *s, const char *prefix)
{
    sf_u32 i = 0;
    while (prefix[i]) {
        if (!s[i] || s_upper(s[i]) != s_upper(prefix[i])) return SF_FALSE;
        ++i;
    }
    return SF_TRUE;
}

static sf_bool s_ends_ci(const char *s, const char *suffix)
{
    sf_u32 ns = s_len(s), nx = s_len(suffix), i;
    if (nx > ns) return SF_FALSE;
    for (i = 0; i < nx; ++i) {
        if (s_upper(s[ns - nx + i]) != s_upper(suffix[i])) return SF_FALSE;
    }
    return SF_TRUE;
}

static sf_bool s_copy(char *dst, sf_u32 cap, const char *src)
{
    sf_u32 i = 0;
    if (cap == 0) return SF_FALSE;
    while (src[i]) {
        if (i + 1 >= cap) { dst[0] = 0; return SF_FALSE; }
        dst[i] = src[i];
        ++i;
    }
    dst[i] = 0;
    return SF_TRUE;
}

static sf_bool s_append(char *dst, sf_u32 cap, const char *src)
{
    sf_u32 d = s_len(dst), i = 0;
    while (src[i]) {
        if (d + i + 1 >= cap) return SF_FALSE;
        dst[d + i] = src[i];
        ++i;
    }
    dst[d + i] = 0;
    return SF_TRUE;
}

static void out_text(const char *s) { plat_write_raw(s, s_len(s)); }
static void out_ch(char c) { plat_write_raw(&c, 1); }
static void out_nl(void) { out_text("\r\n"); }

/* Print a report label padded to a fixed value column. */
static void out_label(const char *label)
{
    sf_u32 n = s_len(label);
    out_text(label);
    while (n < 20u) { out_ch(' '); ++n; }
}

static void out_u32(sf_u32 v)
{
    char b[16]; sf_u32 n = 0;
    if (v == 0) { out_ch('0'); return; }
    while (v && n < (sf_u32)sizeof(b)) { b[n++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (n) out_ch(b[--n]);
}

static void out_s32(sf_s32 v)
{
    sf_u32 u;
    if (v < 0) { out_ch('-'); u = (sf_u32)(-(v + 1)); ++u; }
    else u = (sf_u32)v;
    out_u32(u);
}

/* Division-free 64-bit / 10 for a Win32 build with no compiler runtime. */
static sf_u64 u64_div10(sf_u64 v, sf_u32 *remainder)
{
    sf_u64 q = 0;
    sf_u32 r = 0;
    int i;
    for (i = 63; i >= 0; --i) {
        r = (r << 1) | (sf_u32)((v >> i) & 1u);
        if (r >= 10u) { r -= 10u; q |= ((sf_u64)1u << i); }
    }
    *remainder = r;
    return q;
}

static void out_u64(sf_u64 v)
{
    char b[32]; sf_u32 n = 0, r;
    if (v == 0) { out_ch('0'); return; }
    while (v && n < (sf_u32)sizeof(b)) { v = u64_div10(v, &r); b[n++] = (char)('0' + r); }
    while (n) out_ch(b[--n]);
}

static void out_hex32(sf_u32 v)
{
    static const char hex[] = "0123456789ABCDEF";
    int i;
    for (i = 7; i >= 0; --i) out_ch(hex[(v >> (i * 4)) & 15u]);
}

static void out_u32_pad2(sf_u32 v)
{
    if (v < 10u) out_ch('0');
    out_u32(v);
}

static void out_timestamp_now(void)
{
    sf_u16 y, mo, d, h, mi, se;
    plat_get_local_time(&y, &mo, &d, &h, &mi, &se);
    out_u32((sf_u32)y); out_ch('-'); out_u32_pad2((sf_u32)mo); out_ch('-'); out_u32_pad2((sf_u32)d);
    out_ch(' '); out_u32_pad2((sf_u32)h); out_ch(':'); out_u32_pad2((sf_u32)mi); out_ch(':'); out_u32_pad2((sf_u32)se);
}

static void out_command_line(int argc, char **argv)
{
    int i;
    for (i = 0; i < argc; ++i) {
        sf_bool quote = SF_FALSE;
        const char *p = argv[i];
        if (i) out_ch(' ');
        while (*p) { if (*p == ' ' || *p == '\t') { quote = SF_TRUE; break; } ++p; }
        if (quote) out_ch('"');
        out_text(argv[i]);
        if (quote) out_ch('"');
    }
}

static sf_u16 read_le16(const sf_u8 *p) { return (sf_u16)((sf_u16)p[0] | ((sf_u16)p[1] << 8)); }
static sf_u32 read_le32u(const sf_u8 *p) {
    return (sf_u32)p[0] | ((sf_u32)p[1] << 8) | ((sf_u32)p[2] << 16) | ((sf_u32)p[3] << 24);
}
static sf_s32 read_le32s(const sf_u8 *p) { return (sf_s32)read_le32u(p); }
static void write_le16(sf_u8 *p, sf_u16 v) { p[0] = (sf_u8)(v & 0xFFu); p[1] = (sf_u8)(v >> 8); }
static void write_le32(sf_u8 *p, sf_u32 v) {
    p[0] = (sf_u8)(v & 0xFFu); p[1] = (sf_u8)((v >> 8) & 0xFFu);
    p[2] = (sf_u8)((v >> 16) & 0xFFu); p[3] = (sf_u8)((v >> 24) & 0xFFu);
}

static sf_bool parse_u32(const char *s, sf_u32 *value, const char **endp)
{
    sf_u32 v = 0, n = 0;
    while (*s >= '0' && *s <= '9') {
        sf_u32 d = (sf_u32)(*s - '0');
        if (v > 429496729u || (v == 429496729u && d > 5u)) return SF_FALSE;
        v = v * 10u + d; ++s; ++n;
    }
    if (n == 0) return SF_FALSE;
    *value = v;
    if (endp) *endp = s;
    return SF_TRUE;
}

static sf_bool path_is_abs(const char *p)
{
#ifdef _WIN32
    return (p[0] && p[1] == ':') || p[0] == '\\' || p[0] == '/';
#else
    return p[0] == '/';
#endif
}

static char path_sep(void)
{
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

static sf_bool path_join(char *out, sf_u32 cap, const char *a, const char *b)
{
    sf_u32 n;
    if (path_is_abs(b)) return s_copy(out, cap, b);
    if (!s_copy(out, cap, a)) return SF_FALSE;
    n = s_len(out);
    if (n && out[n-1] != '/' && out[n-1] != '\\') {
        char t[2]; t[0] = path_sep(); t[1] = 0;
        if (!s_append(out, cap, t)) return SF_FALSE;
    }
    return s_append(out, cap, b);
}


static char path_cmp_char(char c)
{
    if (c == '/') c = '\\';
    return s_upper(c);
}

static sf_bool path_eq_ci(const char *a, const char *b)
{
    sf_u32 i = 0;
    while (a[i] && b[i]) {
        if (path_cmp_char(a[i]) != path_cmp_char(b[i])) return SF_FALSE;
        ++i;
    }
    return a[i] == 0 && b[i] == 0;
}

static sf_bool path_eq_trim_ci(const char *a, const char *b)
{
    sf_u32 na = s_len(a), nb = s_len(b), i;
    while (na > 3u && (a[na-1u] == '/' || a[na-1u] == '\\')) --na;
    while (nb > 3u && (b[nb-1u] == '/' || b[nb-1u] == '\\')) --nb;
    if (na != nb) return SF_FALSE;
    for (i = 0; i < na; ++i) if (path_cmp_char(a[i]) != path_cmp_char(b[i])) return SF_FALSE;
    return SF_TRUE;
}

static sf_bool s_append_u32(char *dst, sf_u32 cap, sf_u32 v, sf_u32 min_digits)
{
    char rev[16], fwd[16]; sf_u32 n = 0, i;
    if (v == 0) rev[n++] = '0';
    while (v && n < 15u) { rev[n++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (n < min_digits && n < 15u) rev[n++] = '0';
    for (i = 0; i < n; ++i) fwd[i] = rev[n - 1u - i];
    fwd[n] = 0;
    return s_append(dst, cap, fwd);
}

static sf_bool path_is_inside_dir_ci(const char *path, const char *dir)
{
    sf_u32 nd = s_len(dir), i;
    while (nd && (dir[nd-1u] == '/' || dir[nd-1u] == '\\')) --nd;
    for (i = 0; i < nd; ++i) {
        if (!path[i] || path_cmp_char(path[i]) != path_cmp_char(dir[i])) return SF_FALSE;
    }
    if (!path[nd]) return SF_TRUE;
    return path[nd] == '/' || path[nd] == '\\';
}

static sf_bool path_has_parent_ref(const char *path)
{
    sf_u32 i = 0;
    while (path[i]) {
        while (path[i] == '/' || path[i] == '\\') ++i;
        if (path[i] == '.' && path[i+1] == '.' &&
            (path[i+2] == 0 || path[i+2] == '/' || path[i+2] == '\\')) return SF_TRUE;
        while (path[i] && path[i] != '/' && path[i] != '\\') ++i;
    }
    return SF_FALSE;
}

static void append_conf_number(char *out, sf_u32 cap, sf_u32 conf)
{
    char rev[12], fwd[12]; sf_u32 n = 0, i;
    if (conf < 10u) (void)s_append(out, cap, "0");
    if (conf == 0) { (void)s_append(out, cap, "0"); return; }
    while (conf && n < 11u) { rev[n++] = (char)('0' + conf % 10u); conf /= 10u; }
    for (i = 0; i < n; ++i) fwd[i] = rev[n - 1u - i];
    fwd[n] = 0;
    (void)s_append(out, cap, fwd);
}

static sf_bool make_whoson_path(char *out, sf_u32 cap, const char *home)
{
    char work[SF_MAX_PATH];
    if (!path_join(work, sizeof(work), home, "WORK")) return SF_FALSE;
    return path_join(out, cap, work, "SFWHOSON.DAT");
}

static sf_bool make_sftoss_busy_path(char *out, sf_u32 cap, const char *msgdir)
{
    return path_join(out, cap, msgdir, "SFTOSS.BSY");
}

static sf_bool make_msg_path(char *out, sf_u32 cap, const char *dir, sf_u32 conf, const char *ext)
{
    char name[32];
    name[0] = 0;
    (void)s_append(name, sizeof(name), "SFMSG");
    append_conf_number(name, sizeof(name), conf);
    (void)s_append(name, sizeof(name), ".");
    (void)s_append(name, sizeof(name), ext);
    return path_join(out, cap, dir, name);
}

static void extract_pascal(const sf_u8 *rec, sf_u32 len_off, sf_u32 text_off,
                           sf_u32 max_len, char *out, sf_u32 out_cap)
{
    sf_u32 n = rec[len_off], i;
    if (n > max_len) n = max_len;
    if (n + 1 > out_cap) n = out_cap ? out_cap - 1u : 0u;
    for (i = 0; i < n; ++i) {
        sf_u8 c = rec[text_off + i];
        out[i] = (c >= 32u && c <= 126u) ? (char)c : '.';
    }
    if (out_cap) out[n] = 0;
}

/* ---------- Safety guards and integrity snapshots ---------- */

typedef struct {
    char path[SF_MAX_PATH];
    sf_u64 size;
    sf_u32 fnv1a;
    sf_u32 crc32;
} sf_snapshot_item;

typedef struct {
    sf_snapshot_item *items;
    sf_u32 count;
    sf_u64 total_bytes;
} sf_snapshot_set;

static sf_u32 g_crc_table[256];
static sf_bool g_crc_ready = SF_FALSE;

static void crc32_init(void)
{
    sf_u32 i, j;
    if (g_crc_ready) return;
    for (i = 0; i < 256u; ++i) {
        sf_u32 c = i;
        for (j = 0; j < 8u; ++j) c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        g_crc_table[i] = c;
    }
    g_crc_ready = SF_TRUE;
}

static sf_u32 crc32_bytes_standard(const sf_u8 *data, sf_u32 n)
{
    sf_u32 c = 0xFFFFFFFFu, i;
    crc32_init();
    for (i = 0; i < n; ++i) c = g_crc_table[(c ^ data[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static sf_bool idx_name_crc_matches(const sf_u8 *ptr, const sf_u8 *idx)
{
    sf_u32 fl = ptr[PTR_OFF_FROM_LEN], tl = ptr[PTR_OFF_TO_LEN];
    sf_u32 fcrc, tcrc, fs, ts;
    if (fl > 30u || tl > 61u) return SF_FALSE;
    fcrc = read_le32u(idx); tcrc = read_le32u(idx + 4u);
    fs = crc32_bytes_standard(ptr + PTR_OFF_FROM, fl);
    ts = crc32_bytes_standard(ptr + PTR_OFF_TO, tl);
    return (fcrc == fs || fcrc == (fs ^ 0xFFFFFFFFu)) &&
           (tcrc == ts || tcrc == (ts ^ 0xFFFFFFFFu));
}

static sf_bool hash_file(const char *path, sf_u64 *size_out, sf_u32 *fnv_out, sf_u32 *crc_out)
{
    sf_file f;
    sf_u8 *buf;
    sf_u64 expected, counted = 0;
    sf_u32 fnv = 2166136261u, crc = 0xFFFFFFFFu, got, i;
    if (!plat_file_open(&f, path)) return SF_FALSE;
    if (!plat_file_size(&f, &expected) || !plat_file_seek(&f, 0)) { plat_file_close(&f); return SF_FALSE; }
    buf = (sf_u8 *)plat_alloc(SNAPSHOT_CHUNK_SIZE);
    if (!buf) { plat_file_close(&f); return SF_FALSE; }
    crc32_init();
    for (;;) {
        if (!plat_file_read_some(&f, buf, SNAPSHOT_CHUNK_SIZE, &got)) {
            plat_free(buf); plat_file_close(&f); return SF_FALSE;
        }
        if (got == 0) break;
        counted += got;
        for (i = 0; i < got; ++i) {
            fnv ^= buf[i];
            fnv *= 16777619u;
            crc = g_crc_table[(crc ^ buf[i]) & 0xFFu] ^ (crc >> 8);
        }
    }
    plat_free(buf);
    plat_file_close(&f);
    if (counted != expected) return SF_FALSE;
    *size_out = expected;
    *fnv_out = fnv;
    *crc_out = crc ^ 0xFFFFFFFFu;
    return SF_TRUE;
}

static sf_bool snapshot_add(sf_snapshot_set *set, sf_u32 capacity, const char *path)
{
    if (set->count >= capacity) return SF_FALSE;
    if (!s_copy(set->items[set->count].path, sizeof(set->items[set->count].path), path)) return SF_FALSE;
    ++set->count;
    return SF_TRUE;
}

static sf_bool snapshot_build(sf_snapshot_set *set, const char *mconf_path, const char *msgdir,
                              sf_u32 first, sf_u32 last)
{
    sf_u32 conf_count = last - first + 1u;
    sf_u32 capacity = conf_count * 3u + 1u;
    sf_u32 c;
    char p[SF_MAX_PATH];
    set->items = (sf_snapshot_item *)plat_alloc(capacity * (sf_u32)sizeof(sf_snapshot_item));
    set->count = 0;
    set->total_bytes = 0;
    if (!set->items) return SF_FALSE;
    if (plat_is_file(mconf_path) && !snapshot_add(set, capacity, mconf_path)) return SF_FALSE;
    for (c = first; c <= last; ++c) {
        if (!make_msg_path(p, sizeof(p), msgdir, c, "PTR") || !snapshot_add(set, capacity, p)) return SF_FALSE;
        if (!make_msg_path(p, sizeof(p), msgdir, c, "IDX") || !snapshot_add(set, capacity, p)) return SF_FALSE;
        if (!make_msg_path(p, sizeof(p), msgdir, c, "DAT") || !snapshot_add(set, capacity, p)) return SF_FALSE;
    }
    return SF_TRUE;
}

static void snapshot_free(sf_snapshot_set *set)
{
    plat_free(set->items);
    set->items = (sf_snapshot_item *)0;
    set->count = 0;
    set->total_bytes = 0;
}

static sf_bool snapshot_capture(sf_snapshot_set *set)
{
    sf_u32 i;
    set->total_bytes = 0;
    for (i = 0; i < set->count; ++i) {
        sf_snapshot_item *it = &set->items[i];
        if (!plat_is_file(it->path)) {
            out_text("SAFETY ERROR: required file is missing: "); out_text(it->path); out_nl();
            return SF_FALSE;
        }
        if (!hash_file(it->path, &it->size, &it->fnv1a, &it->crc32)) {
            out_text("SAFETY ERROR: could not create integrity snapshot for: "); out_text(it->path); out_nl();
            return SF_FALSE;
        }
        set->total_bytes += it->size;
    }
    if (g_verbose) {
        out_text("Integrity snapshot:     "); out_u32(set->count); out_text(" files / "); out_u64(set->total_bytes);
        out_text(" bytes hashed"); out_nl();
    }
    return SF_TRUE;
}

static sf_bool snapshot_verify(const sf_snapshot_set *set)
{
    sf_u32 i, changed = 0;
    for (i = 0; i < set->count; ++i) {
        const sf_snapshot_item *it = &set->items[i];
        sf_u64 size;
        sf_u32 fnv, crc;
        if (!plat_is_file(it->path) || !hash_file(it->path, &size, &fnv, &crc)) {
            out_text("  CHANGED/UNREADABLE: "); out_text(it->path); out_nl();
            ++changed;
            continue;
        }
        if (size != it->size || fnv != it->fnv1a || crc != it->crc32) {
            out_text("  CHANGED: "); out_text(it->path); out_nl();
            out_text("    Before size="); out_u64(it->size); out_text(" FNV="); out_hex32(it->fnv1a);
            out_text(" CRC32="); out_hex32(it->crc32); out_nl();
            out_text("    After  size="); out_u64(size); out_text(" FNV="); out_hex32(fnv);
            out_text(" CRC32="); out_hex32(crc); out_nl();
            ++changed;
        }
    }
    if (changed) {
        out_text("SAFETY ABORT: "); out_u32(changed); out_text(" selected file(s) changed during the scan."); out_nl();
        out_text("The report must not be trusted as a single consistent message-base snapshot."); out_nl();
        return SF_FALSE;
    }
    if (g_verbose) { out_text("Integrity verification: PASS - selected files were unchanged"); out_nl(); }
    return SF_TRUE;
}

static sf_bool check_whoson(const char *home, const char *phase)
{
    char path[SF_MAX_PATH];
    sf_file f;
    sf_u64 size;
    sf_u8 data[WHOSON_SCAN_SIZE];
    sf_u32 i, active = 0;
    if (!make_whoson_path(path, sizeof(path), home)) {
        out_text("SAFETY ERROR: SFWHOSON.DAT path is too long."); out_nl(); return SF_FALSE;
    }
    if (!plat_is_file(path)) {
        out_text("SAFETY ERROR: cannot verify callers because SFWHOSON.DAT is missing: "); out_text(path); out_nl();
        out_text("Expected location: <Spitfire home>\\WORK\\SFWHOSON.DAT"); out_nl();
        out_text("Use /HOME= to point SFPACK32 at the real Spitfire home directory."); out_nl();
        return SF_FALSE;
    }
    if (!plat_file_open(&f, path) || !plat_file_size(&f, &size)) {
        out_text("SAFETY ERROR: cannot open/read SFWHOSON.DAT."); out_nl(); return SF_FALSE;
    }
    if (size != (sf_u64)WHOSON_SCAN_SIZE && size != (sf_u64)WHOSON_LIVE_FILE_SIZE) {
        plat_file_close(&f);
        out_text("SAFETY ERROR: unsupported SFWHOSON.DAT size: "); out_u64(size); out_text(" bytes."); out_nl();
        out_text("Expected 1530 bytes (255 slots) or 1536 bytes (live 256-record file)."); out_nl();
        return SF_FALSE;
    }
    if (!plat_file_seek(&f, 0) || !plat_file_read(&f, data, WHOSON_SCAN_SIZE)) {
        plat_file_close(&f);
        out_text("SAFETY ERROR: unable to read the first 1530 bytes of SFWHOSON.DAT."); out_nl();
        return SF_FALSE;
    }
    plat_file_close(&f);
    if (g_verbose) {
        out_text("Caller-status format ["); out_text(phase); out_text("]: "); out_u64(size);
        out_text(" bytes; scanning slots 1..255 using original SFPCKMSG rules"); out_nl();
    }
    for (i = 0; i < WHOSON_RECORD_COUNT; ++i) {
        const sf_u8 *r = data + i * WHOSON_RECORD_SIZE;
        sf_u16 user_no = read_le16(r);
        if (user_no != 0xFFFFu || r[2] == (sf_u8)'M') {
            if (active == 0) {
                out_text("SAFETY ABORT: caller activity found during "); out_text(phase); out_text(":"); out_nl();
            }
            out_text("  SFWHOSON slot "); out_u32(i + 1u); out_text(" UserNo="); out_u32(user_no);
            out_text(" Status=");
            if (r[2] >= 32u && r[2] <= 126u) out_ch((char)r[2]);
            else { out_text("0x"); out_hex32((sf_u32)r[2]); }
            out_nl();
            ++active;
        }
    }
    if (active) {
        out_text("SFPACK32 will not scan while a caller may be online or active in messages."); out_nl();
        return SF_FALSE;
    }
    if (g_verbose) { out_text("Caller safety check ["); out_text(phase); out_text("]: CLEAR"); out_nl(); }
    return SF_TRUE;
}

static sf_bool check_sftoss_busy(const char *msgdir, const char *phase)
{
    char path[SF_MAX_PATH];
    if (!make_sftoss_busy_path(path, sizeof(path), msgdir)) {
        out_text("SAFETY ERROR: SFTOSS.BSY path is too long during "); out_text(phase); out_text("."); out_nl();
        return SF_FALSE;
    }
    if (plat_run_lock_is_owned()) {
        const char *owned = plat_run_lock_owned_path();
        if (!path_eq_ci(path, owned) || !plat_is_file(path)) {
            out_text("SAFETY ERROR: SFPACK32's shared SFTOSS.BSY lock is missing or changed during ");
            out_text(phase); out_text("."); out_nl();
            return SF_FALSE;
        }
        if (g_verbose) {
            out_text("SFToss busy-marker check ["); out_text(phase);
            out_text("]: HELD BY SFPACK32"); out_nl();
        }
        return SF_TRUE;
    }
    if (plat_is_file(path)) {
        out_text("SAFETY ABORT: SFToss32 busy marker exists during "); out_text(phase); out_text(": "); out_text(path); out_nl();
        out_text("SFPACK32 will not scan while SFTOSS.BSY indicates message-base activity."); out_nl();
        return SF_FALSE;
    }
    if (g_verbose) { out_text("SFToss busy-marker check ["); out_text(phase); out_text("]: CLEAR"); out_nl(); }
    return SF_TRUE;
}

static sf_bool check_sftoss32(const char *phase)
{
    sf_bool running;
    if (!plat_process_query("SFTOSS32.EXE", &running)) {
        out_text("SAFETY ERROR: unable to enumerate processes during "); out_text(phase); out_text("."); out_nl();
        return SF_FALSE;
    }
    if (running) {
        out_text("SAFETY ABORT: SFTOSS32.EXE is running during "); out_text(phase); out_text("."); out_nl();
        return SF_FALSE;
    }
    if (g_verbose) { out_text("SFToss32 process check ["); out_text(phase); out_text("]: CLEAR"); out_nl(); }
    return SF_TRUE;
}

static sf_bool safety_checkpoint(const char *home, const char *msgdir, const char *phase)
{
    if (!check_whoson(home, phase)) return SF_FALSE;
    if (!check_sftoss_busy(msgdir, phase)) return SF_FALSE;
    if (!check_sftoss32(phase)) return SF_FALSE;
    return SF_TRUE;
}

/* ---------- CLI ---------- */

typedef struct {
    sf_bool dryrun;
    sf_bool write_mode;
    sf_bool testcopy;
    sf_bool all;
    sf_bool selector_seen;
    sf_bool show_help;
    sf_bool show_version;
    sf_bool verbose;
    sf_u32 first_conf;
    sf_u32 last_conf;
    char home[SF_MAX_PATH];
    char msgdir[SF_MAX_PATH];
    sf_bool msgdir_set;
    sf_bool home_set;
    sf_bool log_enabled;
    sf_bool log_set;
    char log_path[SF_MAX_PATH];
} sf_options;

typedef struct {
    sf_bool enabled;
    sf_bool quit;
    sf_u32 page_rows;
    sf_u32 columns;
    sf_u32 used_rows;
} sf_help_pager;

static sf_u32 help_display_rows(const char *line, sf_u32 columns)
{
    sf_u32 n = s_len(line);
    if (columns == 0u || n == 0u) return 1u;
    return (n / columns) + 1u;
}

static sf_bool help_pause(sf_help_pager *p)
{
    const char *prompt = p->columns >= 48u ?
        "-- More -- Press any key; Q or Esc quits" : "-- More -- Q/Esc";
    sf_u32 i, clear_count = p->columns > 1u ? p->columns - 1u : 1u;
    out_text(prompt);
    p->quit = plat_help_read_quit_key();
    out_ch('\r');
    for (i = 0; i < clear_count; ++i) out_ch(' ');
    out_ch('\r');
    p->used_rows = 0u;
    if (p->quit) out_nl();
    return !p->quit;
}

static sf_bool help_put_line(sf_help_pager *p, const char *line)
{
    sf_u32 need = help_display_rows(line, p->columns);
    if (p->enabled && p->used_rows != 0u && p->used_rows + need > p->page_rows) {
        if (!help_pause(p)) return SF_FALSE;
    }
    out_text(line); out_nl();
    p->used_rows += need;
    return SF_TRUE;
}

static void print_help(void)
{
    static const char *const lines[] = {
        SFPACK32_TITLE,
        "Safeguarded Spitfire v3.7 deleted-message packer.",
        "Public beta: back up first and use only during offline maintenance.",
        "",
        "SYNTAX",
        "  SFPACK32 <selector> <mode> [options]",
        "",
        "CONFERENCE SELECTORS (choose one)",
        "  /ALL                 scan or pack every configured conference",
        "  /CONF#               select one conference, such as /CONF4",
        "  /CONF#..#            select a range, such as /CONF1..6",
        "",
        "MODES (choose one)",
        "  /DRYRUN              read-only preview; message files stay unchanged",
        "  /WRITE              backup, stage, verify, and pack selected conferences",
        "  /WRITE /TESTCOPY     optional marked test-copy mode; refuses live C:\\SF",
        "                       requires <HOME>\\SFPACK32_TESTCOPY.OK",
        "",
        "REPORTING AND INFORMATION",
        "  /V or /VERBOSE       full diagnostic report; default is concise",
        "  /? or /HELP          paged help on a console; full text if redirected",
        "  /VERSION             show the program version and exit",
        "",
        "PATH AND LOG OPTIONS",
        "  /HOME=C:\\path        Spitfire home; default is current directory",
        "  /MSGDIR=C:\\path      message directory; default is <HOME>\\MESSAGE",
        "  /LOG=C:\\file.TXT     append report to a specific text file",
        "  /NOLOG               do not create or append a report file",
        "  /BACKUP              accepted for compatibility; write backups are",
        "                       always mandatory and cannot be disabled",
        "",
        "SHARED TOSSER LOCK",
        "  Every scan atomically creates <MSGDIR>\\SFTOSS.BSY.",
        "  SFToss32 and SFPACK32 therefore cannot access the message base together.",
        "  SFPACK32 removes only the lock it created when the run exits normally.",
        "",
        "OFFLINE WRITE REQUIREMENT",
        "  Before /WRITE, shut down every Spitfire node and prevent caller access.",
        "  Use a scheduled nightly or midnight maintenance window.",
        "",
        "EXAMPLES",
        "  SFPACK32 /ALL /DRYRUN",
        "  SFPACK32 /ALL /DRYRUN /V",
        "  SFPACK32 /CONF2 /WRITE",
        "  SFPACK32 /CONF1..6 /WRITE /V",
        "  SFPACK32 /CONF4 /WRITE /TESTCOPY /HOME=C:\\SFPACK32_TEST",
        "  SFPACK32 /HELP > SFPACK32_HELP.TXT",
        "",
        "PHASE-1 BEHAVIOR",
        "  Purges only Deleted=1 messages, preserves bodyless messages, rebuilds",
        "  DAT/PTR/IDX, fixes proven v4 DANGER, and safely clears a retained reply",
        "  link when its deleted parent is removed.",
        "  /OLD /SIZE /POT /POU /PRM and /NOBACKUP are disabled.",
        "",
        "EXIT CODES",
        "  0  success, successful write, no action, help, or version",
        "  1  dry-run completed with findings, candidates, or warnings",
        "  2  usage/validation error or conservative blocked write",
        "  3  safety abort: caller, shared lock, or SFToss32 activity",
        "  4  lock cleanup, backup, commit, verification, or rollback failure"
    };
    sf_help_pager pager;
    sf_u32 rows = 0u, cols = 0u, i;
    pager.enabled = plat_help_console_info(&rows, &cols);
    pager.quit = SF_FALSE;
    pager.page_rows = pager.enabled && rows > 1u ? rows - 1u : 0u;
    pager.columns = pager.enabled ? cols : 80u;
    pager.used_rows = 0u;
    for (i = 0; i < (sf_u32)(sizeof(lines) / sizeof(lines[0])); ++i) {
        if (!help_put_line(&pager, lines[i])) break;
    }
}

static sf_bool parse_conf_selector(const char *s, sf_u32 *first, sf_u32 *last)
{
    sf_u32 a, b; const char *p;
    if (!parse_u32(s, &a, &p) || a < 1u || a > SF_MAX_CONF) return SF_FALSE;
    if (*p == 0) { *first = a; *last = a; return SF_TRUE; }
    if (p[0] != '.' || p[1] != '.') return SF_FALSE;
    p += 2;
    if (!parse_u32(p, &b, &p) || *p != 0 || b < a || b > SF_MAX_CONF) return SF_FALSE;
    *first = a; *last = b; return SF_TRUE;
}

static sf_bool parse_options(int argc, char **argv, sf_options *o)
{
    int i;
    o->dryrun = o->write_mode = o->testcopy = o->all = o->selector_seen = o->show_help = o->show_version = o->verbose = SF_FALSE;
    o->first_conf = o->last_conf = 0;
    o->home[0] = o->msgdir[0] = o->log_path[0] = 0;
    o->msgdir_set = o->home_set = o->log_set = SF_FALSE;
    o->log_enabled = SF_TRUE;
    if (!plat_get_cwd(o->home, sizeof(o->home))) {
        out_text("ERROR: cannot determine current directory."); out_nl(); return SF_FALSE;
    }
    for (i = 1; i < argc; ++i) {
        const char *a = argv[i];
        if (s_eq_ci(a, "/?") || s_eq_ci(a, "/HELP") || s_eq_ci(a, "-?") || s_eq_ci(a, "-HELP")) o->show_help = SF_TRUE;
        else if (s_eq_ci(a, "/VERSION") || s_eq_ci(a, "-VERSION")) o->show_version = SF_TRUE;
        else if (s_eq_ci(a, "/V") || s_eq_ci(a, "-V") || s_eq_ci(a, "/VERBOSE") || s_eq_ci(a, "-VERBOSE")) o->verbose = SF_TRUE;
        else if (s_eq_ci(a, "/DRYRUN") || s_eq_ci(a, "-DRYRUN")) o->dryrun = SF_TRUE;
        else if (s_eq_ci(a, "/WRITE") || s_eq_ci(a, "-WRITE")) o->write_mode = SF_TRUE;
        else if (s_eq_ci(a, "/TESTCOPY") || s_eq_ci(a, "-TESTCOPY")) o->testcopy = SF_TRUE;
        else if (s_eq_ci(a, "/BACKUP") || s_eq_ci(a, "-BACKUP")) { /* mandatory/default */ }
        else if (s_eq_ci(a, "/NOBACKUP") || s_eq_ci(a, "-NOBACKUP")) {
            out_text("ERROR: /NOBACKUP is disabled; write mode always creates and verifies a backup."); out_nl(); return SF_FALSE;
        }
        else if (s_eq_ci(a, "/ALL") || s_eq_ci(a, "-ALL")) {
            if (o->selector_seen) { out_text("ERROR: specify only one conference selector."); out_nl(); return SF_FALSE; }
            o->selector_seen = o->all = SF_TRUE;
        } else if (s_starts_ci(a, "/CONF") || s_starts_ci(a, "-CONF")) {
            if (o->selector_seen) { out_text("ERROR: specify only one conference selector."); out_nl(); return SF_FALSE; }
            if (!parse_conf_selector(a + 5, &o->first_conf, &o->last_conf)) {
                out_text("ERROR: invalid /CONF selector: "); out_text(a); out_nl(); return SF_FALSE;
            }
            o->selector_seen = SF_TRUE;
        } else if (s_starts_ci(a, "/HOME=") || s_starts_ci(a, "-HOME=")) {
            if (!s_copy(o->home, sizeof(o->home), a + 6)) { out_text("ERROR: /HOME path too long."); out_nl(); return SF_FALSE; }
            o->home_set = SF_TRUE;
        } else if (s_starts_ci(a, "/MSGDIR=") || s_starts_ci(a, "-MSGDIR=")) {
            if (!s_copy(o->msgdir, sizeof(o->msgdir), a + 8)) { out_text("ERROR: /MSGDIR path too long."); out_nl(); return SF_FALSE; }
            o->msgdir_set = SF_TRUE;
        } else if (s_starts_ci(a, "/LOG=") || s_starts_ci(a, "-LOG=")) {
            if (!s_copy(o->log_path, sizeof(o->log_path), a + 5)) { out_text("ERROR: /LOG path too long."); out_nl(); return SF_FALSE; }
            if (!o->log_path[0]) { out_text("ERROR: /LOG requires a filename."); out_nl(); return SF_FALSE; }
            o->log_enabled = o->log_set = SF_TRUE;
        } else if (s_eq_ci(a, "/NOLOG") || s_eq_ci(a, "-NOLOG")) {
            o->log_enabled = SF_FALSE;
        } else {
            out_text("ERROR: unsupported switch: "); out_text(a); out_nl();
            out_text("Use /? or /HELP for the complete command list."); out_nl();
            return SF_FALSE;
        }
    }
    if (o->show_help || o->show_version) return SF_TRUE;
    if (!o->selector_seen) { out_text("ERROR: /ALL, /CONF# or /CONF#..# is required."); out_nl(); return SF_FALSE; }
    if (o->dryrun && o->write_mode) { out_text("ERROR: choose either /DRYRUN or /WRITE, not both."); out_nl(); return SF_FALSE; }
    if (!o->dryrun && !o->write_mode) { out_text("ERROR: /DRYRUN or /WRITE is required."); out_nl(); return SF_FALSE; }
    if (o->dryrun && o->testcopy) { out_text("ERROR: /TESTCOPY is only used with /WRITE."); out_nl(); return SF_FALSE; }
    if (!o->msgdir_set && !path_join(o->msgdir, sizeof(o->msgdir), o->home, "MESSAGE")) {
        out_text("ERROR: message-directory path is too long."); out_nl(); return SF_FALSE;
    }
    if (o->log_enabled) {
        if (!o->log_set) {
            if (!path_join(o->log_path, sizeof(o->log_path), o->home, "SFPACK32_REPORT.TXT")) {
                out_text("ERROR: default log path is too long."); out_nl(); return SF_FALSE;
            }
        } else if (!path_is_abs(o->log_path)) {
            char resolved[SF_MAX_PATH];
            if (!path_join(resolved, sizeof(resolved), o->home, o->log_path) ||
                !s_copy(o->log_path, sizeof(o->log_path), resolved)) {
                out_text("ERROR: resolved log path is too long."); out_nl(); return SF_FALSE;
            }
        }
    }
    return SF_TRUE;
}

/* ---------- Conference config ---------- */

typedef struct {
    sf_u32 count;
    char *names; /* count * 65 */
    sf_bool present;
    sf_u32 errors;
} sf_mconf;

static char *mconf_name(sf_mconf *m, sf_u32 conf)
{
    if (!m->present || conf < 1u || conf > m->count) return (char *)0;
    return m->names + (conf - 1u) * 65u;
}

static void free_mconf(sf_mconf *m)
{
    plat_free(m->names); m->names = (char *)0;
}

static void load_mconf(const char *path, sf_mconf *m)
{
    sf_file f; sf_u64 size; sf_u32 i; sf_u8 rec[MCONF_RECORD_SIZE];
    m->count = 0; m->names = (char *)0; m->present = SF_FALSE; m->errors = 0;
    if (!plat_is_file(path)) return;
    m->present = SF_TRUE;
    if (!plat_file_open(&f, path) || !plat_file_size(&f, &size)) {
        out_text("ERROR: cannot open/read SFMCONF.DAT: "); out_text(path); out_nl(); ++m->errors; return;
    }
    if ((size & (MCONF_RECORD_SIZE - 1u)) != 0 || (size >> 32) != 0) {
        out_text("ERROR: SFMCONF.DAT size is not a valid multiple of 128 bytes."); out_nl(); ++m->errors; plat_file_close(&f); return;
    }
    m->count = (sf_u32)(size >> 7);
    if (m->count == 0 || m->count > SF_MAX_CONF) {
        out_text("ERROR: SFMCONF.DAT conference count is outside 1..999."); out_nl(); ++m->errors; plat_file_close(&f); return;
    }
    m->names = (char *)plat_alloc(m->count * 65u);
    if (!m->names) { out_text("ERROR: out of memory loading SFMCONF.DAT."); out_nl(); ++m->errors; plat_file_close(&f); return; }
    for (i = 0; i < m->count; ++i) {
        char *name = m->names + i * 65u;
        sf_u32 n, j;
        if (!plat_file_read(&f, rec, sizeof(rec))) { out_text("ERROR: short read in SFMCONF.DAT."); out_nl(); ++m->errors; break; }
        n = rec[3]; if (n > 64u) n = 64u;
        for (j = 0; j < n; ++j) { sf_u8 c = rec[4u+j]; name[j] = (c >= 32u && c <= 126u) ? (char)c : '.'; }
        name[n] = 0;
    }
    plat_file_close(&f);
}

/* ---------- Thread metadata helpers ---------- */

typedef struct {
    sf_s32 msg, org;
    sf_u16 where, nrec;
    sf_u8 tm, ts, deleted;
} sf_meta;
typedef struct { sf_s32 key; sf_u8 used; } sf_hash_entry;

typedef struct {
    sf_hash_entry *e;
    sf_u32 cap;
} sf_hash;

static sf_u32 hash_i32(sf_s32 x) { return ((sf_u32)x * 2654435761u); }

static sf_bool hash_init(sf_hash *h, sf_u32 wanted)
{
    sf_u32 cap = 8u;
    while (cap < wanted && cap < 0x40000000u) cap <<= 1;
    h->e = (sf_hash_entry *)plat_alloc(cap * (sf_u32)sizeof(sf_hash_entry));
    h->cap = h->e ? cap : 0;
    return h->e != (sf_hash_entry *)0;
}

static void hash_free(sf_hash *h) { plat_free(h->e); h->e = (sf_hash_entry *)0; h->cap = 0; }

static void hash_insert(sf_hash *h, sf_s32 key)
{
    sf_u32 mask = h->cap - 1u, p = hash_i32(key) & mask;
    while (h->e[p].used && h->e[p].key != key) p = (p + 1u) & mask;
    h->e[p].used = 1; h->e[p].key = key;
}

static sf_bool hash_contains(sf_hash *h, sf_s32 key)
{
    sf_u32 mask = h->cap - 1u, p = hash_i32(key) & mask, start = p;
    while (h->e[p].used) {
        if (h->e[p].key == key) return SF_TRUE;
        p = (p + 1u) & mask; if (p == start) break;
    }
    return SF_FALSE;
}

/* ---------- Inspector and deleted-message packing preview ---------- */

typedef struct {
    sf_u64 ptr_bytes, idx_bytes, dat_bytes;
    sf_u64 projected_ptr_bytes, projected_idx_bytes, projected_dat_bytes;
    sf_u64 projected_reclaimed_bytes;
    sf_u32 ptr_records, idx_records, dat_records;
    sf_u32 projected_ptr_records, projected_idx_records, projected_dat_records;
    sf_u32 deleted, bodyless, danger, normal_roots;
    sf_u32 orphan_replies, root_without_child, duplicate_msg_numbers;
    sf_u32 invalid_dat_ranges, invalid_flag_values, validation_errors;
    sf_u32 idx_identity_mismatches, idx_crc_mismatches;
    sf_u32 dat_overlap_records, dat_unreferenced_records;
    sf_u32 deleted_dat_records, kept_dat_records;
    sf_u32 preview_fix_danger, preview_clear_deleted_parent;
    sf_u32 preview_stale_roots_preserved;
    sf_u32 preview_needs_pack, preview_blocked;
} sf_conf_result;

typedef struct {
    sf_u32 conferences;
    sf_u32 ptr_records, idx_records, dat_records;
    sf_u32 projected_ptr_records, projected_idx_records, projected_dat_records;
    sf_u32 deleted, bodyless, danger, normal_roots;
    sf_u32 orphan_replies, root_without_child, duplicate_msg_numbers;
    sf_u32 validation_errors;
    sf_u32 idx_identity_mismatches, idx_crc_mismatches;
    sf_u32 dat_overlap_records, dat_unreferenced_records;
    sf_u32 preview_fix_danger, preview_clear_deleted_parent;
    sf_u32 preview_stale_roots_preserved;
    sf_u32 conferences_needing_pack, conferences_blocked;
    sf_u64 current_bytes, projected_bytes, reclaimed_bytes;
} sf_totals;

static void print_size_line(const char *label, sf_u64 bytes, sf_u32 records, sf_u32 record_size)
{
    out_text("  "); out_text(label); out_text(": "); out_u64(bytes); out_text(" bytes / ");
    out_u32(records); out_text(" records x "); out_u32(record_size); out_nl();
}

static void print_record_identity(const sf_u8 *rec, sf_u32 slot, const char *kind)
{
    char from[32], to[64], subj[145];
    sf_s32 msg = read_le32s(rec + PTR_OFF_MSG_NUMBER);
    sf_s32 org = read_le32s(rec + PTR_OFF_ORG_MSG_NUMBER);
    extract_pascal(rec, PTR_OFF_FROM_LEN, PTR_OFF_FROM, 30u, from, sizeof(from));
    extract_pascal(rec, PTR_OFF_TO_LEN, PTR_OFF_TO, 61u, to, sizeof(to));
    extract_pascal(rec, PTR_OFF_SUBJ_LEN, PTR_OFF_SUBJ, 144u, subj, sizeof(subj));
    out_text("    "); out_text(kind); out_text(" slot "); out_u32(slot);
    out_text(": Msg="); out_s32(msg); out_text(" Org="); out_s32(org);
    out_text(" TM="); out_u32(rec[PTR_OFF_THREAD_MSG]);
    out_text(" TS="); out_u32(rec[PTR_OFF_THREAD_START]);
    out_text(" Deleted="); out_u32(rec[PTR_OFF_DELETED]);
    out_text(" Where="); out_u32(read_le16(rec + PTR_OFF_WHERE));
    out_text(" Records="); out_u32(read_le16(rec + PTR_OFF_NUM_RECORDS)); out_nl();
    out_text("      From="); out_text(from); out_text("  To="); out_text(to); out_nl();
    out_text("      Subject="); out_text(subj); out_nl();
}

static void print_slot_identity(sf_file *pf, sf_u32 slot, const char *kind)
{
    sf_u8 rec[PTR_RECORD_SIZE];
    sf_u64 offset = (sf_u64)(slot - 1u) * PTR_RECORD_SIZE;
    if (!plat_file_seek(pf, offset) || !plat_file_read(pf, rec, sizeof(rec))) {
        out_text("    "); out_text(kind); out_text(" slot "); out_u32(slot);
        out_text(": unable to reread PTR identity"); out_nl();
        return;
    }
    print_record_identity(rec, slot, kind);
}

static void print_projection_line(const char *label, sf_u32 before, sf_u32 after, sf_u32 record_size)
{
    out_text("    "); out_text(label); out_text(": "); out_u32(before); out_text(" -> "); out_u32(after);
    out_text(" records ("); out_u64((sf_u64)before * record_size); out_text(" -> ");
    out_u64((sf_u64)after * record_size); out_text(" bytes)"); out_nl();
}

static void print_concise_conf_result(const sf_conf_result *r, sf_bool write_mode)
{
    out_text("  RESULT: ");
    if (r->validation_errors) {
        out_text("ERROR - "); out_u32(r->validation_errors); out_text(" validation error(s); no write allowed."); out_nl();
        return;
    }
    if (r->preview_blocked) {
        out_text("BLOCKED - no write allowed");
        if (r->deleted) { out_text("; deleted="); out_u32(r->deleted); }
        if (r->dat_overlap_records) { out_text("; DAT overlaps="); out_u32(r->dat_overlap_records); }
        if (r->dat_unreferenced_records) { out_text("; unreferenced DAT="); out_u32(r->dat_unreferenced_records); }
        if (r->orphan_replies) { out_text("; orphan replies="); out_u32(r->orphan_replies); }
        out_text("."); out_nl();
    } else if (r->preview_needs_pack) {
        out_text(write_mode ? "READY TO PACK/FIX" : "WOULD PACK/FIX");
        out_text(" - deleted="); out_u32(r->deleted);
        out_text("; DANGER fixes="); out_u32(r->preview_fix_danger);
        out_text("; reply links cleared="); out_u32(r->preview_clear_deleted_parent);
        out_text("; PTR/IDX "); out_u32(r->ptr_records); out_text(" -> "); out_u32(r->projected_ptr_records);
        out_text("; DAT "); out_u32(r->dat_records); out_text(" -> "); out_u32(r->projected_dat_records);
        out_text("; reclaim="); out_u64(r->projected_reclaimed_bytes); out_text(" bytes."); out_nl();
    } else {
        out_text("NO CHANGES."); out_nl();
    }
    if (r->bodyless || r->root_without_child || r->orphan_replies || r->idx_identity_mismatches ||
        r->idx_crc_mismatches || r->dat_overlap_records || r->dat_unreferenced_records) {
        out_text("  FINDINGS:");
        if (r->bodyless) { out_text(" bodyless="); out_u32(r->bodyless); }
        if (r->root_without_child) { out_text(" root-no-child="); out_u32(r->root_without_child); }
        if (r->orphan_replies) { out_text(" orphan-replies="); out_u32(r->orphan_replies); }
        if (r->idx_identity_mismatches) { out_text(" stale-IDX="); out_u32(r->idx_identity_mismatches); }
        if (r->idx_crc_mismatches) { out_text(" IDX-CRC-errors="); out_u32(r->idx_crc_mismatches); }
        if (r->dat_overlap_records) { out_text(" DAT-overlaps="); out_u32(r->dat_overlap_records); }
        if (r->dat_unreferenced_records) { out_text(" unreferenced-DAT="); out_u32(r->dat_unreferenced_records); }
        out_nl();
    }
}

static sf_bool inspect_conf(const char *msgdir, sf_u32 conf, const char *name, sf_conf_result *r, sf_bool write_mode)
{
    char ptr_path[SF_MAX_PATH], idx_path[SF_MAX_PATH], dat_path[SF_MAX_PATH];
    sf_file pf, ix, df; sf_bool p_open = SF_FALSE, i_open = SF_FALSE, d_open = SF_FALSE;
    sf_u8 rec[PTR_RECORD_SIZE], idxrec[IDX_RECORD_SIZE]; sf_u32 slot;
    sf_meta *meta = (sf_meta *)0;
    sf_hash child_orgs, msg_set, kept_msg_set, kept_child_orgs;
    sf_bool child_ok = SF_FALSE, msg_ok = SF_FALSE, kept_msg_ok = SF_FALSE, kept_child_ok = SF_FALSE;
    sf_u8 *dat_cover = (sf_u8 *)0;
    sf_u32 unique_dat = 0, i;

    { sf_u8 *z = (sf_u8 *)r; for (i = 0; i < (sf_u32)sizeof(*r); ++i) z[i] = 0; }
    child_orgs.e = msg_set.e = kept_msg_set.e = kept_child_orgs.e = (sf_hash_entry *)0;
    child_orgs.cap = msg_set.cap = kept_msg_set.cap = kept_child_orgs.cap = 0;

    out_nl(); out_text("CONF "); if (conf < 10u) out_ch('0'); out_u32(conf);
    if (name && name[0]) { out_text(" - "); out_text(name); }
    out_nl();

    (void)make_msg_path(ptr_path, sizeof(ptr_path), msgdir, conf, "PTR");
    (void)make_msg_path(idx_path, sizeof(idx_path), msgdir, conf, "IDX");
    (void)make_msg_path(dat_path, sizeof(dat_path), msgdir, conf, "DAT");

    if (!plat_is_file(ptr_path)) { out_text("  ERROR: missing "); out_text(ptr_path); out_nl(); ++r->validation_errors; }
    else if (!plat_file_open(&pf, ptr_path)) { out_text("  ERROR: cannot open PTR."); out_nl(); ++r->validation_errors; }
    else { p_open = SF_TRUE; if (!plat_file_size(&pf, &r->ptr_bytes)) { out_text("  ERROR: cannot determine PTR size."); out_nl(); ++r->validation_errors; } }

    if (!plat_is_file(idx_path)) { out_text("  ERROR: missing "); out_text(idx_path); out_nl(); ++r->validation_errors; }
    else if (!plat_file_open(&ix, idx_path)) { out_text("  ERROR: cannot open IDX."); out_nl(); ++r->validation_errors; }
    else { i_open = SF_TRUE; if (!plat_file_size(&ix, &r->idx_bytes)) { out_text("  ERROR: cannot determine IDX size."); out_nl(); ++r->validation_errors; } }

    if (!plat_is_file(dat_path)) { out_text("  ERROR: missing "); out_text(dat_path); out_nl(); ++r->validation_errors; }
    else if (!plat_file_open(&df, dat_path)) { out_text("  ERROR: cannot open DAT."); out_nl(); ++r->validation_errors; }
    else { d_open = SF_TRUE; if (!plat_file_size(&df, &r->dat_bytes)) { out_text("  ERROR: cannot determine DAT size."); out_nl(); ++r->validation_errors; } }

    if (!p_open || !i_open || !d_open) goto done;

    if ((r->ptr_bytes & 255u) != 0 || (r->ptr_bytes >> 32) != 0) { out_text("  ERROR: PTR size is not a supported multiple of 256 bytes."); out_nl(); ++r->validation_errors; }
    else r->ptr_records = (sf_u32)(r->ptr_bytes >> 8);
    if ((r->idx_bytes & 15u) != 0 || (r->idx_bytes >> 32) != 0) { out_text("  ERROR: IDX size is not a supported multiple of 16 bytes."); out_nl(); ++r->validation_errors; }
    else r->idx_records = (sf_u32)(r->idx_bytes >> 4);
    if ((r->dat_bytes & 127u) != 0 || (r->dat_bytes >> 32) != 0) { out_text("  ERROR: DAT size is not a supported multiple of 128 bytes."); out_nl(); ++r->validation_errors; }
    else r->dat_records = (sf_u32)(r->dat_bytes >> 7);

    if (g_verbose) {
        print_size_line("PTR", r->ptr_bytes, r->ptr_records, PTR_RECORD_SIZE);
        print_size_line("IDX", r->idx_bytes, r->idx_records, IDX_RECORD_SIZE);
        print_size_line("DAT", r->dat_bytes, r->dat_records, DAT_RECORD_SIZE);
    }

    if (r->ptr_records != r->idx_records) {
        out_text("  ERROR: PTR/IDX record-count mismatch ("); out_u32(r->ptr_records); out_text(" vs "); out_u32(r->idx_records); out_text(")."); out_nl();
        ++r->validation_errors;
    }
    if (r->dat_records > 65536u) {
        out_text("  ERROR: DAT exceeds 65,536 records and cannot be addressed safely by the 16-bit PTR Where field."); out_nl();
        ++r->validation_errors;
    }
    if (r->validation_errors) goto summary;
    if (r->ptr_records > 2000000u) { out_text("  ERROR: PTR has more than 2,000,000 records; scan safety limit reached."); out_nl(); ++r->validation_errors; goto summary; }

    meta = (sf_meta *)plat_alloc(r->ptr_records * (sf_u32)sizeof(sf_meta));
    dat_cover = (sf_u8 *)plat_alloc(r->dat_records ? r->dat_records : 1u);
    if ((r->ptr_records && !meta) || !dat_cover) { out_text("  ERROR: out of memory for preview validation."); out_nl(); ++r->validation_errors; goto summary; }
    child_ok = hash_init(&child_orgs, r->ptr_records * 2u + 1u);
    msg_ok = hash_init(&msg_set, r->ptr_records * 2u + 1u);
    kept_msg_ok = hash_init(&kept_msg_set, r->ptr_records * 2u + 1u);
    kept_child_ok = hash_init(&kept_child_orgs, r->ptr_records * 2u + 1u);
    if (!child_ok || !msg_ok || !kept_msg_ok || !kept_child_ok) { out_text("  ERROR: out of memory for thread indexes."); out_nl(); ++r->validation_errors; goto summary; }

    if (!plat_file_seek(&pf, 0) || !plat_file_seek(&ix, 0)) { out_text("  ERROR: cannot seek PTR/IDX to start."); out_nl(); ++r->validation_errors; goto summary; }
    for (slot = 1u; slot <= r->ptr_records; ++slot) {
        sf_u8 tm, ts, deleted; sf_u16 where, nrec; sf_s32 msg, org;
        sf_u32 j, overlap_in_record = 0;
        if (!plat_file_read(&pf, rec, sizeof(rec)) || !plat_file_read(&ix, idxrec, sizeof(idxrec))) {
            out_text("  ERROR: short PTR/IDX read at slot "); out_u32(slot); out_text("."); out_nl(); ++r->validation_errors; break;
        }
        tm = rec[PTR_OFF_THREAD_MSG]; ts = rec[PTR_OFF_THREAD_START]; deleted = rec[PTR_OFF_DELETED];
        where = read_le16(rec + PTR_OFF_WHERE); nrec = read_le16(rec + PTR_OFF_NUM_RECORDS);
        msg = read_le32s(rec + PTR_OFF_MSG_NUMBER); org = read_le32s(rec + PTR_OFF_ORG_MSG_NUMBER);
        if (read_le32s(idxrec + 8u) != msg || read_le32s(idxrec + 12u) != org) ++r->idx_identity_mismatches;
        if (!idx_name_crc_matches(rec, idxrec)) ++r->idx_crc_mismatches;
        meta[slot-1u].msg = msg; meta[slot-1u].org = org; meta[slot-1u].where = where;
        meta[slot-1u].nrec = nrec; meta[slot-1u].tm = tm; meta[slot-1u].ts = ts; meta[slot-1u].deleted = deleted;

        if (deleted != 0) { ++r->deleted; r->deleted_dat_records += nrec; if (g_verbose) print_record_identity(rec, slot, write_mode ? "WILL-PURGE" : "WOULD-PURGE"); }
        else { r->kept_dat_records += nrec; hash_insert(&kept_msg_set, msg); }
        if (nrec == 0) { ++r->bodyless; if (g_verbose) print_record_identity(rec, slot, "BODYLESS-NOT-PURGED"); }
        if ((sf_u32)where + (sf_u32)nrec > r->dat_records) {
            ++r->invalid_dat_ranges; ++r->validation_errors;
            out_text("    ERROR slot "); out_u32(slot); out_text(": DAT range Where="); out_u32(where);
            out_text(" Records="); out_u32(nrec); out_text(" exceeds DAT count "); out_u32(r->dat_records); out_text("."); out_nl();
            if (g_verbose) print_record_identity(rec, slot, "INVALID-DAT");
        } else {
            for (j = (sf_u32)where; j < (sf_u32)where + (sf_u32)nrec; ++j) {
                if (dat_cover[j] == 0u) { dat_cover[j] = 1u; ++unique_dat; }
                else {
                    if (dat_cover[j] == 1u) ++r->dat_overlap_records;
                    if (dat_cover[j] != 255u) ++dat_cover[j];
                    ++overlap_in_record;
                }
            }
            if (overlap_in_record && g_verbose) {
                out_text("    DAT-OVERLAP: slot "); out_u32(slot); out_text(" range Where="); out_u32(where);
                out_text(" Records="); out_u32(nrec); out_text(" overlaps "); out_u32(overlap_in_record);
                out_text(" already-referenced DAT record(s)."); out_nl();
                print_record_identity(rec, slot, "OVERLAP-DETAIL");
            }
        }
        if (tm > 1u || ts > 1u || deleted > 1u) ++r->invalid_flag_values;
        if (rec[PTR_OFF_FROM_LEN] > 30u || rec[PTR_OFF_TO_LEN] > 61u || rec[PTR_OFF_SUBJ_LEN] > 144u) {
            out_text("    ERROR slot "); out_u32(slot); out_text(": Pascal string length exceeds its PTR field."); out_nl();
            ++r->validation_errors;
        }
        if (tm == 1u && ts == 0u && org == msg) {
            ++r->danger; if (g_verbose) print_record_identity(rec, slot, "DANGER");
            if (!deleted) ++r->preview_fix_danger;
        }
        if (tm == 1u && ts == 0u && org != msg) {
            hash_insert(&child_orgs, org);
            if (!deleted) hash_insert(&kept_child_orgs, org);
        }
        if (hash_contains(&msg_set, msg)) ++r->duplicate_msg_numbers;
        else hash_insert(&msg_set, msg);
    }

    if (unique_dat <= r->dat_records) r->dat_unreferenced_records = r->dat_records - unique_dat;

    for (i = 0; i < r->ptr_records; ++i) {
        if (meta[i].tm == 1u && meta[i].ts == 1u && meta[i].org == meta[i].msg) {
            if (hash_contains(&child_orgs, meta[i].msg)) ++r->normal_roots;
            else { ++r->root_without_child; if (g_verbose) print_slot_identity(&pf, i + 1u, "ROOT-NO-CHILD"); }
            if (!meta[i].deleted && !hash_contains(&kept_child_orgs, meta[i].msg)) ++r->preview_stale_roots_preserved;
        }
        if (meta[i].tm == 1u && meta[i].ts == 0u && meta[i].org != meta[i].msg && !hash_contains(&msg_set, meta[i].org)) {
            ++r->orphan_replies;
            if (g_verbose) print_slot_identity(&pf, i + 1u, "ORPHAN-REPLY");
        }
        if (!meta[i].deleted && meta[i].tm == 1u && meta[i].ts == 0u && meta[i].org != meta[i].msg &&
            hash_contains(&msg_set, meta[i].org) && !hash_contains(&kept_msg_set, meta[i].org)) {
            ++r->preview_clear_deleted_parent;
            if (g_verbose) print_slot_identity(&pf, i + 1u, write_mode ? "WILL-CLEAR-DELETED-PARENT" : "WOULD-CLEAR-DELETED-PARENT");
        }
    }
    if (r->duplicate_msg_numbers) {
        out_text("  ERROR: duplicate MsgNumber count: "); out_u32(r->duplicate_msg_numbers); out_nl();
        r->validation_errors += r->duplicate_msg_numbers;
    }
    if (r->invalid_flag_values) {
        out_text("  ERROR: records with non-boolean TM/TS/Deleted flags: "); out_u32(r->invalid_flag_values); out_nl();
        r->validation_errors += r->invalid_flag_values;
    }
    if (r->idx_crc_mismatches) {
        out_text("  ERROR: IDX name CRC does not match PTR From/To under either known Spitfire convention: ");
        out_u32(r->idx_crc_mismatches); out_nl();
        r->validation_errors += r->idx_crc_mismatches;
    }

    r->projected_ptr_records = r->ptr_records - r->deleted;
    r->projected_idx_records = r->idx_records - r->deleted;
    r->projected_dat_records = r->dat_records;
    r->projected_ptr_bytes = (sf_u64)r->projected_ptr_records * PTR_RECORD_SIZE;
    r->projected_idx_bytes = (sf_u64)r->projected_idx_records * IDX_RECORD_SIZE;
    r->projected_dat_bytes = r->dat_bytes;
    r->preview_needs_pack = (r->deleted || r->preview_fix_danger || r->preview_clear_deleted_parent) ? 1u : 0u;

    if (r->deleted) {
        if (r->dat_overlap_records || r->dat_unreferenced_records || r->orphan_replies) {
            r->preview_blocked = 1u;
            r->projected_ptr_records = r->ptr_records;
            r->projected_idx_records = r->idx_records;
            r->projected_dat_records = r->dat_records;
            r->projected_ptr_bytes = r->ptr_bytes;
            r->projected_idx_bytes = r->idx_bytes;
            r->projected_dat_bytes = r->dat_bytes;
        } else {
            r->projected_dat_records = r->kept_dat_records;
            r->projected_dat_bytes = (sf_u64)r->projected_dat_records * DAT_RECORD_SIZE;
        }
    }
    if (!r->preview_blocked) {
        sf_u64 before = r->ptr_bytes + r->idx_bytes + r->dat_bytes;
        sf_u64 after = r->projected_ptr_bytes + r->projected_idx_bytes + r->projected_dat_bytes;
        if (after <= before) r->projected_reclaimed_bytes = before - after;
    }

summary:
    if (g_verbose) {
        out_text("  Deleted records:      "); out_u32(r->deleted); out_nl();
        out_text("  Bodyless records:     "); out_u32(r->bodyless); out_nl();
        out_text("  DANGER records:       "); out_u32(r->danger); out_nl();
        out_text("  Normal roots:         "); out_u32(r->normal_roots); out_nl();
        out_text("  Root w/o child warn:  "); out_u32(r->root_without_child); out_nl();
        out_text("  Orphan reply warn:    "); out_u32(r->orphan_replies); out_nl();
        out_text("  IDX identity stale:   "); out_u32(r->idx_identity_mismatches); out_nl();
        out_text("  IDX CRC errors:       "); out_u32(r->idx_crc_mismatches); out_nl();
        out_text("  DAT overlap records:  "); out_u32(r->dat_overlap_records); out_nl();
        out_text("  Unreferenced DAT:     "); out_u32(r->dat_unreferenced_records); out_nl();
        out_text("  Validation errors:    "); out_u32(r->validation_errors); out_nl();
    
        if (p_open && i_open && d_open && r->validation_errors == 0) {
            out_text(write_mode ? "  ---------------- WRITE PLAN ---------------------" : "  ---------------- PACKING PREVIEW ----------------"); out_nl();
            if (r->preview_blocked) {
                out_text("    RESULT: BLOCKED - Phase-1 cannot safely rewrite this conference."); out_nl();
                if (r->dat_overlap_records) { out_text("    Reason: overlapping PTR-to-DAT ranges."); out_nl(); }
                if (r->dat_unreferenced_records) { out_text("    Reason: unreferenced DAT records would be discarded."); out_nl(); }
                if (r->orphan_replies) { out_text("    Reason: pre-existing orphan thread replies."); out_nl(); }
            } else if (!r->preview_needs_pack) {
                out_text("    RESULT: NO CHANGES - Phase-1 leaves this conference untouched."); out_nl();
            } else {
                out_text(write_mode ? "    RESULT: READY TO PACK/FIX after all safeguards pass." : "    RESULT: WOULD PACK/FIX - preview only; no files changed."); out_nl();
            }
            print_projection_line("PTR", r->ptr_records, r->projected_ptr_records, PTR_RECORD_SIZE);
            print_projection_line("IDX", r->idx_records, r->projected_idx_records, IDX_RECORD_SIZE);
            print_projection_line("DAT", r->dat_records, r->projected_dat_records, DAT_RECORD_SIZE);
            out_text("    Deleted-message DAT records:       "); out_u32(r->deleted_dat_records); out_nl();
            out_text("    Proven DANGER records to clear:     "); out_u32(r->preview_fix_danger); out_nl();
            out_text("    Replies cleared after parent purge: "); out_u32(r->preview_clear_deleted_parent); out_nl();
            out_text("    Root-without-child metadata kept:   "); out_u32(r->preview_stale_roots_preserved); out_nl();
            out_text(r->preview_needs_pack ? "    IDX identity fields rebuilt:        " : "    IDX identity stale/left untouched:  ");
            out_u32(r->idx_identity_mismatches); out_nl();
            out_text("    Estimated bytes reclaimed:          "); out_u64(r->projected_reclaimed_bytes); out_nl();
        }
    } else {
        print_concise_conf_result(r, write_mode);
    }

done:
    if (p_open) plat_file_close(&pf);
    if (i_open) plat_file_close(&ix);
    if (d_open) plat_file_close(&df);
    if (child_ok) hash_free(&child_orgs);
    if (msg_ok) hash_free(&msg_set);
    if (kept_msg_ok) hash_free(&kept_msg_set);
    if (kept_child_ok) hash_free(&kept_child_orgs);
    plat_free(dat_cover);
    plat_free(meta);
    return r->validation_errors == 0;
}


/* Backup-folder detection is platform-specific only at the directory API edge. */
static sf_u32 list_backup_folders(const char *msgdir)
{
    sf_u32 count = 0;
#ifdef _WIN32
    char pattern[SF_MAX_PATH]; SF_FIND_DATAA fd; SF_HANDLE h;
    if (!path_join(pattern, sizeof(pattern), msgdir, "SFTHREADFIX-BAK-*")) return 0;
    h = FindFirstFileA(pattern, &fd);
    if (h == SF_INVALID_HANDLE) return 0;
    do {
        if ((fd.dwFileAttributes & SF_FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (g_verbose) { out_text("  "); out_text(fd.cFileName); out_nl(); } ++count;
        }
    } while (FindNextFileA(h, &fd));
    (void)FindClose(h);
#else
    DIR *d = opendir(msgdir); struct dirent *de;
    if (!d) return 0;
    while ((de = readdir(d)) != NULL) {
        char p[SF_MAX_PATH];
        if (!s_starts_ci(de->d_name, "SFTHREADFIX-BAK-")) continue;
        if (path_join(p, sizeof(p), msgdir, de->d_name) && plat_is_dir(p)) {
            if (g_verbose) { out_text("  "); out_text(de->d_name); out_nl(); } ++count;
        }
    }
    closedir(d);
#endif
    return count;
}

static void add_totals(sf_totals *t, const sf_conf_result *r)
{
    ++t->conferences;
    t->ptr_records += r->ptr_records; t->idx_records += r->idx_records; t->dat_records += r->dat_records;
    t->projected_ptr_records += r->projected_ptr_records;
    t->projected_idx_records += r->projected_idx_records;
    t->projected_dat_records += r->projected_dat_records;
    t->deleted += r->deleted; t->bodyless += r->bodyless; t->danger += r->danger; t->normal_roots += r->normal_roots;
    t->orphan_replies += r->orphan_replies; t->root_without_child += r->root_without_child;
    t->duplicate_msg_numbers += r->duplicate_msg_numbers; t->validation_errors += r->validation_errors;
    t->idx_identity_mismatches += r->idx_identity_mismatches; t->idx_crc_mismatches += r->idx_crc_mismatches;
    t->dat_overlap_records += r->dat_overlap_records; t->dat_unreferenced_records += r->dat_unreferenced_records;
    t->preview_fix_danger += r->preview_fix_danger;
    t->preview_clear_deleted_parent += r->preview_clear_deleted_parent;
    t->preview_stale_roots_preserved += r->preview_stale_roots_preserved;
    if (r->preview_needs_pack) ++t->conferences_needing_pack;
    if (r->preview_blocked) ++t->conferences_blocked;
    t->current_bytes += r->ptr_bytes + r->idx_bytes + r->dat_bytes;
    t->projected_bytes += r->projected_ptr_bytes + r->projected_idx_bytes + r->projected_dat_bytes;
    t->reclaimed_bytes += r->projected_reclaimed_bytes;
}

static void print_concise_totals(const sf_totals *t, sf_u32 config_errors, sf_u32 backups, sf_bool write_mode)
{
    out_nl(); out_text("======================= SUMMARY ============================"); out_nl();
    out_text("Conferences: scanned="); out_u32(t->conferences);
    out_text("; needing action="); out_u32(t->conferences_needing_pack);
    out_text("; blocked="); out_u32(t->conferences_blocked); out_nl();
    out_text("Planned work: deleted="); out_u32(t->deleted);
    out_text("; DANGER fixes="); out_u32(t->preview_fix_danger);
    out_text("; reply links cleared="); out_u32(t->preview_clear_deleted_parent); out_nl();
    out_text("Records: PTR/IDX "); out_u32(t->ptr_records); out_text(" -> "); out_u32(t->projected_ptr_records);
    out_text("; DAT "); out_u32(t->dat_records); out_text(" -> "); out_u32(t->projected_dat_records); out_nl();
    out_text("Estimated bytes reclaimed: "); out_u64(t->reclaimed_bytes); out_nl();
    if (t->bodyless || t->root_without_child || t->orphan_replies || t->idx_identity_mismatches ||
        t->idx_crc_mismatches || t->dat_overlap_records || t->dat_unreferenced_records ||
        t->validation_errors || config_errors || backups) {
        out_text("Findings:");
        if (t->bodyless) { out_text(" bodyless="); out_u32(t->bodyless); }
        if (t->root_without_child) { out_text(" root-no-child="); out_u32(t->root_without_child); }
        if (t->orphan_replies) { out_text(" orphan-replies="); out_u32(t->orphan_replies); }
        if (t->idx_identity_mismatches) { out_text(" stale-IDX="); out_u32(t->idx_identity_mismatches); }
        if (t->idx_crc_mismatches) { out_text(" IDX-CRC-errors="); out_u32(t->idx_crc_mismatches); }
        if (t->dat_overlap_records) { out_text(" DAT-overlaps="); out_u32(t->dat_overlap_records); }
        if (t->dat_unreferenced_records) { out_text(" unreferenced-DAT="); out_u32(t->dat_unreferenced_records); }
        if (t->validation_errors || config_errors) { out_text(" validation-errors="); out_u32(t->validation_errors + config_errors); }
        if (backups) { out_text(" ignored-backup-folders="); out_u32(backups); }
        out_nl();
    }
    out_text(write_mode ? "WRITE PLAN: " : "PREVIEW: ");
    if (t->conferences_blocked) out_text("BLOCKED conference(s) are selected; no write is allowed.");
    else if (t->validation_errors + config_errors) out_text("VALIDATION ERROR; no write is allowed.");
    else if (t->conferences_needing_pack) out_text(write_mode ? "ready after remaining safeguards pass." : "changes would be made; no files changed.");
    else out_text("no selected conference needs a change.");
    out_nl();
}

static sf_u32 discover_last_conf(const char *msgdir)
{
    sf_u32 c, last = 0; char p[SF_MAX_PATH];
    for (c = 1; c <= SF_MAX_CONF; ++c) {
        (void)make_msg_path(p, sizeof(p), msgdir, c, "PTR");
        if (plat_is_file(p)) last = c;
        else if (last && c > last + 20u) break;
    }
    return last;
}

/* ---------- Safeguarded Phase-1 writer ---------- */

typedef struct {
    sf_u32 conf;
    sf_conf_result scan;
    sf_bool needs_action;
    sf_bool temp_ready;
    sf_bool replaced_dat;
    sf_bool replaced_ptr;
    sf_bool replaced_idx;
    char ptr_path[SF_MAX_PATH], idx_path[SF_MAX_PATH], dat_path[SF_MAX_PATH];
    char ptr_new[SF_MAX_PATH], idx_new[SF_MAX_PATH], dat_new[SF_MAX_PATH];
    char ptr_backup[SF_MAX_PATH], idx_backup[SF_MAX_PATH], dat_backup[SF_MAX_PATH];
    sf_u64 expected_ptr_size, expected_idx_size, expected_dat_size;
    sf_u32 expected_ptr_fnv, expected_ptr_crc;
    sf_u32 expected_idx_fnv, expected_idx_crc;
    sf_u32 expected_dat_fnv, expected_dat_crc;
} sf_write_plan;

static const char *path_basename(const char *path)
{
    const char *p = path, *last = path;
    while (*p) { if (*p == '/' || *p == '\\') last = p + 1; ++p; }
    return last;
}

static sf_bool make_testcopy_marker_path(char *out, sf_u32 cap, const char *home)
{
    return path_join(out, cap, home, SF_TESTCOPY_MARKER);
}

static sf_bool copy_file_raw(const char *src, const char *dst)
{
    sf_file in, out;
    sf_u8 *buf = (sf_u8 *)0;
    sf_u32 got;
    sf_bool ok = SF_FALSE, in_open = SF_FALSE, out_open = SF_FALSE;
#ifdef _WIN32
    in.h = out.h = SF_INVALID_HANDLE;
#else
    in.fp = out.fp = (FILE *)0;
#endif
    if (!plat_file_open(&in, src)) goto done;
    in_open = SF_TRUE;
    if (!plat_file_create(&out, dst)) goto done;
    out_open = SF_TRUE;
    buf = (sf_u8 *)plat_alloc(SNAPSHOT_CHUNK_SIZE);
    if (!buf) goto done;
    for (;;) {
        if (!plat_file_read_some(&in, buf, SNAPSHOT_CHUNK_SIZE, &got)) goto done;
        if (got == 0) break;
        if (!plat_file_write(&out, buf, got)) goto done;
    }
    if (!plat_file_flush(&out)) goto done;
    ok = SF_TRUE;
done:
    plat_free(buf);
    if (in_open) plat_file_close(&in);
    if (out_open) plat_file_close(&out);
    if (!ok) (void)plat_delete_file(dst);
    return ok;
}

static sf_bool files_hash_equal(const char *a, const char *b)
{
    sf_u64 as, bs; sf_u32 af, ac, bf, bc;
    return hash_file(a, &as, &af, &ac) && hash_file(b, &bs, &bf, &bc) &&
           as == bs && af == bf && ac == bc;
}

static sf_bool copy_file_verified(const char *src, const char *dst)
{
    if (!copy_file_raw(src, dst)) return SF_FALSE;
    if (!files_hash_equal(src, dst)) { (void)plat_delete_file(dst); return SF_FALSE; }
    return SF_TRUE;
}

static sf_bool append_backup_name(char *name, sf_u32 cap, sf_u16 y, sf_u16 mo, sf_u16 d,
                                  sf_u16 h, sf_u16 mi, sf_u16 se, sf_u32 suffix)
{
    name[0] = 0;
    if (!s_append(name, cap, "SFPACK32-") ||
        !s_append_u32(name, cap, y, 4u) || !s_append_u32(name, cap, mo, 2u) ||
        !s_append_u32(name, cap, d, 2u) || !s_append(name, cap, "-") ||
        !s_append_u32(name, cap, h, 2u) || !s_append_u32(name, cap, mi, 2u) ||
        !s_append_u32(name, cap, se, 2u)) return SF_FALSE;
    if (suffix) {
        if (!s_append(name, cap, "-") || !s_append_u32(name, cap, suffix, 2u)) return SF_FALSE;
    }
    return SF_TRUE;
}

static sf_bool create_backup_dir(const char *home, char *out, sf_u32 cap)
{
    char root[SF_MAX_PATH], name[80], candidate[SF_MAX_PATH];
    sf_u16 y, mo, d, h, mi, se; sf_u32 suffix;
    if (!path_join(root, sizeof(root), home, SF_BACKUP_ROOT)) return SF_FALSE;
    if (!plat_create_dir(root)) return SF_FALSE;
    plat_get_local_time(&y, &mo, &d, &h, &mi, &se);
    for (suffix = 0; suffix < 100u; ++suffix) {
        if (!append_backup_name(name, sizeof(name), y, mo, d, h, mi, se, suffix)) return SF_FALSE;
        if (!path_join(candidate, sizeof(candidate), root, name)) return SF_FALSE;
        if (plat_is_dir(candidate) || plat_is_file(candidate)) continue;
        if (!plat_create_dir(candidate)) return SF_FALSE;
        return s_copy(out, cap, candidate);
    }
    return SF_FALSE;
}

static sf_bool make_new_path(char *out, sf_u32 cap, const char *orig)
{
    if (!s_copy(out, cap, orig)) return SF_FALSE;
    return s_append(out, cap, ".NEW");
}

static sf_bool init_write_plan(sf_write_plan *p, const char *msgdir, sf_u32 conf, const sf_conf_result *r)
{
    sf_u8 *z = (sf_u8 *)p; sf_u32 i;
    for (i = 0; i < (sf_u32)sizeof(*p); ++i) z[i] = 0;
    p->conf = conf;
    { sf_u8 *d = (sf_u8 *)&p->scan; const sf_u8 *q = (const sf_u8 *)r;
      for (i = 0; i < (sf_u32)sizeof(p->scan); ++i) d[i] = q[i]; }
    p->needs_action = r->preview_needs_pack && !r->preview_blocked && r->validation_errors == 0;
    if (!make_msg_path(p->ptr_path, sizeof(p->ptr_path), msgdir, conf, "PTR") ||
        !make_msg_path(p->idx_path, sizeof(p->idx_path), msgdir, conf, "IDX") ||
        !make_msg_path(p->dat_path, sizeof(p->dat_path), msgdir, conf, "DAT") ||
        !make_new_path(p->ptr_new, sizeof(p->ptr_new), p->ptr_path) ||
        !make_new_path(p->idx_new, sizeof(p->idx_new), p->idx_path) ||
        !make_new_path(p->dat_new, sizeof(p->dat_new), p->dat_path)) return SF_FALSE;
    return SF_TRUE;
}

static void cleanup_plan_temps(sf_write_plan *p)
{
    if (p->ptr_new[0]) (void)plat_delete_file(p->ptr_new);
    if (p->idx_new[0]) (void)plat_delete_file(p->idx_new);
    if (p->dat_new[0]) (void)plat_delete_file(p->dat_new);
    p->temp_ready = SF_FALSE;
}

static sf_bool copy_dat_range(sf_file *src, sf_file *dst, sf_u16 where, sf_u16 nrec, sf_u8 *buf)
{
    sf_u64 bytes = (sf_u64)nrec * DAT_RECORD_SIZE;
    sf_u64 offset = (sf_u64)where * DAT_RECORD_SIZE;
    if (!plat_file_seek(src, offset)) return SF_FALSE;
    while (bytes) {
        sf_u32 chunk = bytes > SNAPSHOT_CHUNK_SIZE ? SNAPSHOT_CHUNK_SIZE : (sf_u32)bytes;
        if (!plat_file_read(src, buf, chunk) || !plat_file_write(dst, buf, chunk)) return SF_FALSE;
        bytes -= chunk;
    }
    return SF_TRUE;
}

static sf_bool build_temp_conf(sf_write_plan *p)
{
    sf_file pf, ix, df, op, oi, od;
    sf_bool pf_o = SF_FALSE, ix_o = SF_FALSE, df_o = SF_FALSE;
    sf_bool op_o = SF_FALSE, oi_o = SF_FALSE, od_o = SF_FALSE;
    sf_hash kept; sf_bool kept_ok = SF_FALSE, ok = SF_FALSE;
    sf_u8 ptr[PTR_RECORD_SIZE], idx[IDX_RECORD_SIZE];
    sf_u8 *buf = (sf_u8 *)0; sf_u32 slot, kept_count = 0, new_dat = 0;
#ifdef _WIN32
    pf.h = ix.h = df.h = op.h = oi.h = od.h = SF_INVALID_HANDLE;
#else
    pf.fp = ix.fp = df.fp = op.fp = oi.fp = od.fp = (FILE *)0;
#endif
    kept.e = (sf_hash_entry *)0; kept.cap = 0;
    if (!p->needs_action) return SF_TRUE;
    if (plat_is_file(p->ptr_new) || plat_is_file(p->idx_new) || plat_is_file(p->dat_new)) {
        out_text("WRITE ERROR: stale .NEW file exists for CONF"); out_u32(p->conf);
        out_text(". Remove it only after confirming no earlier write is recoverable."); out_nl();
        return SF_FALSE;
    }
    if (!plat_file_open(&pf, p->ptr_path)) goto done;
    pf_o = SF_TRUE;
    if (!plat_file_open(&ix, p->idx_path)) goto done;
    ix_o = SF_TRUE;
    if (!plat_file_open(&df, p->dat_path)) goto done;
    df_o = SF_TRUE;
    if (!hash_init(&kept, p->scan.ptr_records * 2u + 1u)) goto done;
    kept_ok = SF_TRUE;
    if (!plat_file_seek(&pf, 0)) goto done;
    for (slot = 0; slot < p->scan.ptr_records; ++slot) {
        if (!plat_file_read(&pf, ptr, sizeof(ptr))) goto done;
        if (ptr[PTR_OFF_DELETED] == 0u) hash_insert(&kept, read_le32s(ptr + PTR_OFF_MSG_NUMBER));
    }
    if (!plat_file_seek(&pf, 0) || !plat_file_seek(&ix, 0)) goto done;
    if (!plat_file_create(&op, p->ptr_new)) goto done;
    op_o = SF_TRUE;
    if (!plat_file_create(&oi, p->idx_new)) goto done;
    oi_o = SF_TRUE;
    if (!plat_file_create(&od, p->dat_new)) goto done;
    od_o = SF_TRUE;
    buf = (sf_u8 *)plat_alloc(SNAPSHOT_CHUNK_SIZE);
    if (!buf) goto done;

    for (slot = 1u; slot <= p->scan.ptr_records; ++slot) {
        sf_s32 msg, org; sf_u8 tm, ts; sf_u16 where, nrec;
        if (!plat_file_read(&pf, ptr, sizeof(ptr)) || !plat_file_read(&ix, idx, sizeof(idx))) goto done;
        if (ptr[PTR_OFF_DELETED] != 0u) continue;
        msg = read_le32s(ptr + PTR_OFF_MSG_NUMBER);
        org = read_le32s(ptr + PTR_OFF_ORG_MSG_NUMBER);
        tm = ptr[PTR_OFF_THREAD_MSG]; ts = ptr[PTR_OFF_THREAD_START];
        where = read_le16(ptr + PTR_OFF_WHERE); nrec = read_le16(ptr + PTR_OFF_NUM_RECORDS);
        if (tm == 1u && ts == 0u && org == msg) {
            ptr[PTR_OFF_THREAD_MSG] = 0u; ptr[PTR_OFF_THREAD_START] = 1u;
        } else if (tm == 1u && ts == 0u && org != msg && !hash_contains(&kept, org)) {
            ptr[PTR_OFF_THREAD_MSG] = 0u; ptr[PTR_OFF_THREAD_START] = 1u;
            org = msg; write_le32(ptr + PTR_OFF_ORG_MSG_NUMBER, (sf_u32)org);
        }
        if (new_dat > 65535u) goto done;
        write_le16(ptr + PTR_OFF_WHERE, (sf_u16)new_dat);
        write_le32(idx + 8u, (sf_u32)msg);
        write_le32(idx + 12u, (sf_u32)org);
        if (!plat_file_write(&op, ptr, sizeof(ptr)) || !plat_file_write(&oi, idx, sizeof(idx))) goto done;
        if (p->scan.deleted) {
            if (!copy_dat_range(&df, &od, where, nrec, buf)) goto done;
        }
        new_dat += nrec; ++kept_count;
    }
    if (!p->scan.deleted) {
        sf_u32 got;
        if (!plat_file_seek(&df, 0)) goto done;
        for (;;) {
            if (!plat_file_read_some(&df, buf, SNAPSHOT_CHUNK_SIZE, &got)) goto done;
            if (!got) break;
            if (!plat_file_write(&od, buf, got)) goto done;
        }
        new_dat = p->scan.dat_records;
    }
    if (kept_count != p->scan.projected_ptr_records || new_dat != p->scan.projected_dat_records) goto done;
    if (!plat_file_flush(&op) || !plat_file_flush(&oi) || !plat_file_flush(&od)) goto done;
    ok = SF_TRUE;
done:
    plat_free(buf);
    if (pf_o) plat_file_close(&pf);
    if (ix_o) plat_file_close(&ix);
    if (df_o) plat_file_close(&df);
    if (op_o) plat_file_close(&op);
    if (oi_o) plat_file_close(&oi);
    if (od_o) plat_file_close(&od);
    if (kept_ok) hash_free(&kept);
    if (!ok) cleanup_plan_temps(p);
    return ok;
}

static sf_bool validate_plan_files(sf_write_plan *p, sf_bool temp_files, sf_bool capture_hashes)
{
    const char *ptr_path = temp_files ? p->ptr_new : p->ptr_path;
    const char *idx_path = temp_files ? p->idx_new : p->idx_path;
    const char *dat_path = temp_files ? p->dat_new : p->dat_path;
    sf_file pf, ix; sf_bool pf_o = SF_FALSE, ix_o = SF_FALSE, ok = SF_FALSE;
    sf_u64 ps, is, ds; sf_u32 pfv, pcr, ifv, icr, dfv, dcr;
    sf_u32 pr, ir, dr, slot, i, unique_dat = 0;
    sf_u8 ptr[PTR_RECORD_SIZE], idx[IDX_RECORD_SIZE];
    sf_meta *meta = (sf_meta *)0; sf_u8 *cover = (sf_u8 *)0;
    sf_hash msgs; sf_bool msgs_ok = SF_FALSE;
#ifdef _WIN32
    pf.h = ix.h = SF_INVALID_HANDLE;
#else
    pf.fp = ix.fp = (FILE *)0;
#endif
    msgs.e = (sf_hash_entry *)0; msgs.cap = 0;
    if (!hash_file(ptr_path, &ps, &pfv, &pcr) || !hash_file(idx_path, &is, &ifv, &icr) ||
        !hash_file(dat_path, &ds, &dfv, &dcr)) goto done;
    if ((ps & 255u) || (is & 15u) || (ds & 127u) || (ps >> 32) || (is >> 32) || (ds >> 32)) goto done;
    pr = (sf_u32)(ps >> 8); ir = (sf_u32)(is >> 4); dr = (sf_u32)(ds >> 7);
    if (pr != p->scan.projected_ptr_records || ir != p->scan.projected_idx_records ||
        dr != p->scan.projected_dat_records || pr != ir) goto done;
    meta = (sf_meta *)plat_alloc(pr * (sf_u32)sizeof(sf_meta));
    cover = (sf_u8 *)plat_alloc(dr ? dr : 1u);
    if ((pr && !meta) || !cover || !hash_init(&msgs, pr * 2u + 1u)) goto done;
    msgs_ok = SF_TRUE;
    if (!plat_file_open(&pf, ptr_path)) goto done;
    pf_o = SF_TRUE;
    if (!plat_file_open(&ix, idx_path)) goto done;
    ix_o = SF_TRUE;
    for (slot = 0; slot < pr; ++slot) {
        sf_s32 msg, org; sf_u16 where, nrec; sf_u32 j;
        if (!plat_file_read(&pf, ptr, sizeof(ptr)) || !plat_file_read(&ix, idx, sizeof(idx))) goto done;
        msg = read_le32s(ptr + PTR_OFF_MSG_NUMBER); org = read_le32s(ptr + PTR_OFF_ORG_MSG_NUMBER);
        where = read_le16(ptr + PTR_OFF_WHERE); nrec = read_le16(ptr + PTR_OFF_NUM_RECORDS);
        if (ptr[PTR_OFF_DELETED] != 0u || ptr[PTR_OFF_THREAD_MSG] > 1u || ptr[PTR_OFF_THREAD_START] > 1u) goto done;
        if (ptr[PTR_OFF_THREAD_MSG] == 1u && ptr[PTR_OFF_THREAD_START] == 0u && org == msg) goto done;
        if (read_le32s(idx + 8u) != msg || read_le32s(idx + 12u) != org || !idx_name_crc_matches(ptr, idx)) goto done;
        if ((sf_u32)where + (sf_u32)nrec > dr || hash_contains(&msgs, msg)) goto done;
        hash_insert(&msgs, msg);
        meta[slot].msg = msg; meta[slot].org = org; meta[slot].where = where; meta[slot].nrec = nrec;
        meta[slot].tm = ptr[PTR_OFF_THREAD_MSG]; meta[slot].ts = ptr[PTR_OFF_THREAD_START]; meta[slot].deleted = 0;
        if (p->scan.deleted) {
            for (j = where; j < (sf_u32)where + nrec; ++j) {
                if (cover[j]) goto done;
                cover[j] = 1u; ++unique_dat;
            }
        }
    }
    for (i = 0; i < pr; ++i) {
        if (meta[i].tm == 1u && meta[i].ts == 0u && meta[i].org != meta[i].msg && !hash_contains(&msgs, meta[i].org)) goto done;
    }
    if (p->scan.deleted && unique_dat != dr) goto done;
    if (capture_hashes) {
        p->expected_ptr_size = ps; p->expected_ptr_fnv = pfv; p->expected_ptr_crc = pcr;
        p->expected_idx_size = is; p->expected_idx_fnv = ifv; p->expected_idx_crc = icr;
        p->expected_dat_size = ds; p->expected_dat_fnv = dfv; p->expected_dat_crc = dcr;
    } else {
        if (ps != p->expected_ptr_size || pfv != p->expected_ptr_fnv || pcr != p->expected_ptr_crc ||
            is != p->expected_idx_size || ifv != p->expected_idx_fnv || icr != p->expected_idx_crc ||
            ds != p->expected_dat_size || dfv != p->expected_dat_fnv || dcr != p->expected_dat_crc) goto done;
    }
    ok = SF_TRUE;
done:
    if (pf_o) plat_file_close(&pf);
    if (ix_o) plat_file_close(&ix);
    if (msgs_ok) hash_free(&msgs);
    plat_free(meta); plat_free(cover);
    return ok;
}

static sf_bool backup_named_file(const char *src, const char *backup_dir, char *dst_out, sf_u32 dst_cap, sf_bool required)
{
    char dst[SF_MAX_PATH];
    if (!plat_is_file(src)) return required ? SF_FALSE : SF_TRUE;
    if (!path_join(dst, sizeof(dst), backup_dir, path_basename(src))) return SF_FALSE;
    if (!copy_file_verified(src, dst)) return SF_FALSE;
    if (dst_out && !s_copy(dst_out, dst_cap, dst)) return SF_FALSE;
    if (g_verbose) { out_text("  Backed up: "); out_text(src); out_text(" -> "); out_text(dst); out_nl(); }
    return SF_TRUE;
}

static sf_bool backup_plan(sf_write_plan *p, const char *msgdir, const char *backup_dir)
{
    char optional[SF_MAX_PATH];
    if (!backup_named_file(p->ptr_path, backup_dir, p->ptr_backup, sizeof(p->ptr_backup), SF_TRUE) ||
        !backup_named_file(p->idx_path, backup_dir, p->idx_backup, sizeof(p->idx_backup), SF_TRUE) ||
        !backup_named_file(p->dat_path, backup_dir, p->dat_backup, sizeof(p->dat_backup), SF_TRUE)) return SF_FALSE;
    if (make_msg_path(optional, sizeof(optional), msgdir, p->conf, "LMR") &&
        !backup_named_file(optional, backup_dir, (char *)0, 0, SF_FALSE)) return SF_FALSE;
    if (make_msg_path(optional, sizeof(optional), msgdir, p->conf, "SIG") &&
        !backup_named_file(optional, backup_dir, (char *)0, 0, SF_FALSE)) return SF_FALSE;
    return SF_TRUE;
}

static sf_bool restore_one(const char *backup, const char *original)
{
    char rb[SF_MAX_PATH];
    if (!s_copy(rb, sizeof(rb), original) || !s_append(rb, sizeof(rb), ".ROLLBACK")) return SF_FALSE;
    (void)plat_delete_file(rb);
    if (!copy_file_verified(backup, rb)) return SF_FALSE;
    if (!plat_replace_file(rb, original)) { (void)plat_delete_file(rb); return SF_FALSE; }
    return files_hash_equal(backup, original);
}

static sf_bool rollback_plan(sf_write_plan *p)
{
    sf_bool ok = SF_TRUE;
    if (p->replaced_dat && !restore_one(p->dat_backup, p->dat_path)) ok = SF_FALSE;
    if (p->replaced_ptr && !restore_one(p->ptr_backup, p->ptr_path)) ok = SF_FALSE;
    if (p->replaced_idx && !restore_one(p->idx_backup, p->idx_path)) ok = SF_FALSE;
    p->replaced_dat = p->replaced_ptr = p->replaced_idx = SF_FALSE;
    cleanup_plan_temps(p);
    return ok;
}

static sf_bool commit_plan(sf_write_plan *p)
{
    if (!plat_replace_file(p->dat_new, p->dat_path)) return SF_FALSE;
    p->replaced_dat = SF_TRUE;
    if (!plat_replace_file(p->ptr_new, p->ptr_path)) return SF_FALSE;
    p->replaced_ptr = SF_TRUE;
    if (!plat_replace_file(p->idx_new, p->idx_path)) return SF_FALSE;
    p->replaced_idx = SF_TRUE;
    p->temp_ready = SF_FALSE;
    return SF_TRUE;
}

static sf_bool plan_path_expected(const char *path, sf_write_plan *plans, sf_u32 count,
                                  sf_u64 *size, sf_u32 *fnv, sf_u32 *crc)
{
    sf_u32 i;
    for (i = 0; i < count; ++i) if (plans[i].needs_action) {
        if (path_eq_ci(path, plans[i].ptr_path)) { *size=plans[i].expected_ptr_size; *fnv=plans[i].expected_ptr_fnv; *crc=plans[i].expected_ptr_crc; return SF_TRUE; }
        if (path_eq_ci(path, plans[i].idx_path)) { *size=plans[i].expected_idx_size; *fnv=plans[i].expected_idx_fnv; *crc=plans[i].expected_idx_crc; return SF_TRUE; }
        if (path_eq_ci(path, plans[i].dat_path)) { *size=plans[i].expected_dat_size; *fnv=plans[i].expected_dat_fnv; *crc=plans[i].expected_dat_crc; return SF_TRUE; }
    }
    return SF_FALSE;
}

static sf_bool verify_postwrite_snapshot(const sf_snapshot_set *set, sf_write_plan *plans, sf_u32 plan_count)
{
    sf_u32 i, bad = 0;
    for (i = 0; i < set->count; ++i) {
        const sf_snapshot_item *it = &set->items[i];
        sf_u64 expect_size = it->size, size; sf_u32 expect_fnv = it->fnv1a, expect_crc = it->crc32, fnv, crc;
        (void)plan_path_expected(it->path, plans, plan_count, &expect_size, &expect_fnv, &expect_crc);
        if (!hash_file(it->path, &size, &fnv, &crc) || size != expect_size || fnv != expect_fnv || crc != expect_crc) {
            out_text("  POST-WRITE VERIFY FAILED: "); out_text(it->path); out_nl(); ++bad;
        }
    }
    if (bad) return SF_FALSE;
    if (g_verbose) { out_text("Post-write integrity verification: PASS"); out_nl(); }
    return SF_TRUE;
}

static int sfpack_main(int argc, char **argv)
{
    sf_options o;
    sf_mconf mc;
    sf_totals totals;
    sf_conf_result cr;
    sf_snapshot_set snaps;
    sf_write_plan *plans = (sf_write_plan *)0;
    char mconf_path[SF_MAX_PATH], whoson_path[SF_MAX_PATH], sftoss_busy_path[SF_MAX_PATH];
    char testcopy_marker_path[SF_MAX_PATH], active_marker_path[SF_MAX_PATH];
    char backup_dir[SF_MAX_PATH], outbound_path[SF_MAX_PATH];
    sf_u32 first = 0, last = 0, c, backups = 0, i, plan_count = 0, action_count = 0;
    sf_bool log_open = SF_FALSE, mc_loaded = SF_FALSE, snaps_built = SF_FALSE;
    sf_bool run_lock_acquired = SF_FALSE;
    sf_bool safety_ok = SF_FALSE, report_started = SF_FALSE, write_committed = SF_FALSE;
    sf_bool rollback_ok = SF_TRUE;
    int exit_code = 2;

    testcopy_marker_path[0] = active_marker_path[0] = 0;
    backup_dir[0] = outbound_path[0] = 0;
    snaps.items = (sf_snapshot_item *)0; snaps.count = 0; snaps.total_bytes = 0;
    if (!parse_options(argc, argv, &o)) { out_text("Use SFPACK32 /HELP for syntax."); out_nl(); return 2; }
    if (o.show_help) { print_help(); return 0; }
    if (o.show_version) { out_text(SFPACK32_TITLE); out_nl(); return 0; }
    g_verbose = o.verbose;

    if (!path_join(mconf_path, sizeof(mconf_path), o.home, "SFMCONF.DAT") ||
        !make_whoson_path(whoson_path, sizeof(whoson_path), o.home) ||
        !make_sftoss_busy_path(sftoss_busy_path, sizeof(sftoss_busy_path), o.msgdir) ||
        !make_testcopy_marker_path(testcopy_marker_path, sizeof(testcopy_marker_path), o.home) ||
        !path_join(outbound_path, sizeof(outbound_path), o.msgdir, "SFOUTBOUND.SEQ")) {
        out_text("ERROR: Spitfire control-file path is too long."); out_nl(); return 2;
    }
    if (o.log_enabled) {
        if (path_has_parent_ref(o.log_path)) {
            out_text("ERROR: /LOG path may not contain a '..' parent-directory segment."); out_nl(); return 2;
        }
        if (!s_ends_ci(o.log_path, ".TXT")) {
            out_text("ERROR: /LOG must use a .TXT filename."); out_nl(); return 2;
        }
        if (path_is_inside_dir_ci(o.log_path, o.msgdir)) {
            out_text("ERROR: /LOG may not be created inside the MESSAGE directory."); out_nl(); return 2;
        }
        if (path_eq_ci(o.log_path, mconf_path) || path_eq_ci(o.log_path, whoson_path) ||
            path_eq_ci(o.log_path, sftoss_busy_path) || path_eq_ci(o.log_path, testcopy_marker_path)) {
            out_text("ERROR: /LOG may not overwrite a Spitfire or SFPACK32 control file."); out_nl(); return 2;
        }
        if (!plat_log_open(o.log_path)) {
            out_text("ERROR: cannot create log file: "); out_text(o.log_path); out_nl();
            out_text("Use /NOLOG only when intentionally testing without a report file."); out_nl();
            return 2;
        }
        log_open = SF_TRUE;
    }

    out_nl();
    out_text("############################################################"); out_nl();
    out_text("SFPACK32 REPORT RUN"); out_nl();
    out_label("Started:"); out_timestamp_now(); out_nl();
    out_label("Version:"); out_text(SFPACK32_VERSION); out_nl();
    out_label("Command line:"); out_command_line(argc, argv); out_nl();
    out_text("############################################################"); out_nl();
    report_started = SF_TRUE;

    if (!plat_is_dir(o.msgdir)) {
        out_text("ERROR: message directory does not exist: "); out_text(o.msgdir); out_nl();
        goto cleanup;
    }
    plat_install_interrupt_cleanup();
    if (!plat_run_lock_acquire(sftoss_busy_path)) {
        exit_code = 3;
        if (plat_is_file(sftoss_busy_path)) {
            out_text("SAFETY ABORT: shared message-base lock already exists: ");
            out_text(sftoss_busy_path); out_nl();
            out_text("SFToss32 or another SFPACK32 run may already be active."); out_nl();
        } else {
            out_text("SAFETY ERROR: could not atomically create the shared message-base lock: ");
            out_text(sftoss_busy_path); out_nl();
        }
        goto safety_abort;
    }
    run_lock_acquired = SF_TRUE;
    out_text("Shared SFTOSS.BSY lock: ACQUIRED - SFToss32 is blocked for this run."); out_nl();
    if (o.write_mode) {
        out_nl();
        out_text("============================================================"); out_nl();
        out_text("WARNING: OFFLINE MAINTENANCE REQUIRED FOR /WRITE"); out_nl();
        out_text("Shut down every Spitfire node and prevent caller access before continuing."); out_nl();
        out_text("Use a scheduled nightly or midnight maintenance window."); out_nl();
        out_text("============================================================"); out_nl();
        if (o.testcopy) {
            if (path_eq_trim_ci(o.home, "C:\\SF") || path_eq_trim_ci(o.msgdir, "C:\\SF\\MESSAGE")) {
                out_text("WRITE REFUSED: /TESTCOPY will not write the known C:\\SF paths."); out_nl();
                out_text("Choose a separate test home, or omit /TESTCOPY for normal /WRITE mode."); out_nl();
                goto cleanup;
            }
            if (!plat_is_file(testcopy_marker_path)) {
                out_text("WRITE REFUSED: required test-copy marker is missing: "); out_text(testcopy_marker_path); out_nl();
                out_text("Copy SFPACK32_TESTCOPY.OK into the root of the separate test home."); out_nl();
                goto cleanup;
            }
            (void)s_copy(active_marker_path, sizeof(active_marker_path), testcopy_marker_path);
        } else {
            out_text("WRITE ENABLED: explicit /WRITE opt-in accepted."); out_nl();
            out_text("Confirm a current external backup exists before continuing."); out_nl();
        }
    }

    load_mconf(mconf_path, &mc);
    mc_loaded = SF_TRUE;
    if (o.all) {
        if (mc.present && mc.count) { first = 1; last = mc.count; }
        else {
            last = discover_last_conf(o.msgdir); first = 1;
            if (!last) {
                out_text("ERROR: /ALL found neither usable SFMCONF.DAT nor SFMSGxx.PTR files."); out_nl();
                goto cleanup;
            }
        }
    } else { first = o.first_conf; last = o.last_conf; }
    plan_count = last - first + 1u;
    plans = (sf_write_plan *)plat_alloc(plan_count * (sf_u32)sizeof(sf_write_plan));
    if (!plans) { out_text("ERROR: out of memory allocating conference plans."); out_nl(); goto cleanup; }
    { sf_u8 *z = (sf_u8 *)&totals; for (i = 0; i < (sf_u32)sizeof(totals); ++i) z[i] = 0; }

    out_text("============================================================"); out_nl();
    out_text(SFPACK32_TITLE); out_nl();
    if (o.write_mode) out_text(o.testcopy ? "MODE: /WRITE /TESTCOPY - BACKUP + STAGED PACKING" :
                                             "MODE: /WRITE - BACKUP + STAGED PACKING");
    else out_text("MODE: /DRYRUN PACKING PREVIEW - message-base files opened READ ONLY");
    out_nl();
    out_text("============================================================"); out_nl();
    out_label("Home:"); out_text(o.home); out_nl();
    out_label("Message directory:"); out_text(o.msgdir); out_nl();
    out_label("Conference config:"); out_text(mconf_path);
    if (mc.present && mc.count) { out_text(" ("); out_u32(mc.count); out_text(" records)"); }
    else out_text(" (not usable; /ALL fallback may use PTR files)");
    out_nl();
    out_label("Caller status:"); out_text(whoson_path); out_nl();
    out_label("Shared tosser lock:"); out_text(sftoss_busy_path); out_text(" (owned by SFPACK32)"); out_nl();
    if (o.write_mode && o.testcopy) { out_label("Test-copy marker:"); out_text(active_marker_path); out_nl(); }
    out_label("Selected:"); out_text("CONF"); out_u32(first);
    if (last != first) { out_text("..CONF"); out_u32(last); }
    out_nl();
    if (o.log_enabled) { out_label("Log file:"); out_text(o.log_path); out_nl(); }
    else { out_label("Log file:"); out_text("disabled by /NOLOG"); out_nl(); }
    out_label("Report detail:"); out_text(o.verbose ? "VERBOSE (/V)" : "STANDARD (concise)"); out_nl();
    out_nl();

    out_text("====================== SAFETY =============================="); out_nl();
    if (!safety_checkpoint(o.home, o.msgdir, "initial preflight")) { exit_code = 3; goto safety_abort; }
    if (!snapshot_build(&snaps, mconf_path, o.msgdir, first, last)) {
        out_text("ERROR: unable to allocate/build the integrity file list."); out_nl(); goto cleanup;
    }
    snaps_built = SF_TRUE;
    if (!snapshot_capture(&snaps)) { exit_code = 3; goto safety_abort; }
    if (!safety_checkpoint(o.home, o.msgdir, "immediately before scan")) { exit_code = 3; goto safety_abort; }
    out_text("Safety preflight:      PASS"); out_nl();

    out_nl();
    backups = list_backup_folders(o.msgdir);
    if (g_verbose) {
        out_text("Backup folders detected inside MESSAGE (ignored as non-live data):"); out_nl();
        if (!backups) out_text("  none\r\n");
        out_text("Backup folder count: "); out_u32(backups); out_nl();
    } else if (backups) {
        out_text("Ignored SFTHREADFIX backup folders inside MESSAGE: "); out_u32(backups); out_nl();
    }

    for (c = first; c <= last; ++c) {
        sf_u32 pi = c - first;
        (void)inspect_conf(o.msgdir, c, mconf_name(&mc, c), &cr, o.write_mode);
        if (!init_write_plan(&plans[pi], o.msgdir, c, &cr)) {
            out_text("ERROR: path construction failed for CONF"); out_u32(c); out_text("."); out_nl();
            ++totals.validation_errors;
        }
        if (plans[pi].needs_action) ++action_count;
        add_totals(&totals, &cr);
    }

    out_nl(); out_text("=================== POST-SCAN SAFETY ======================="); out_nl();
    if (!safety_checkpoint(o.home, o.msgdir, "immediately after scan")) { exit_code = 3; goto safety_abort; }
    if (!snapshot_verify(&snaps)) { exit_code = 3; goto safety_abort; }
    if (!safety_checkpoint(o.home, o.msgdir, "scan verification")) { exit_code = 3; goto safety_abort; }
    out_text("Scan safety result:    PASS"); out_nl();

    if (g_verbose) {
        out_nl(); out_text("======================= OVERALL ============================"); out_nl();
        out_text("Conferences scanned:   "); out_u32(totals.conferences); out_nl();
        out_text("PTR records:           "); out_u32(totals.ptr_records); out_nl();
        out_text("IDX records:           "); out_u32(totals.idx_records); out_nl();
        out_text("DAT records:           "); out_u32(totals.dat_records); out_nl();
        out_text("Deleted records:       "); out_u32(totals.deleted); out_nl();
        out_text("Bodyless records:      "); out_u32(totals.bodyless); out_nl();
        out_text("DANGER records:        "); out_u32(totals.danger); out_nl();
        out_text("Normal roots:          "); out_u32(totals.normal_roots); out_nl();
        out_text("Root w/o child warns:  "); out_u32(totals.root_without_child); out_nl();
        out_text("Orphan reply warns:    "); out_u32(totals.orphan_replies); out_nl();
        out_text("IDX identity stale:    "); out_u32(totals.idx_identity_mismatches); out_nl();
        out_text("IDX CRC errors:        "); out_u32(totals.idx_crc_mismatches); out_nl();
        out_text("DAT overlap records:   "); out_u32(totals.dat_overlap_records); out_nl();
        out_text("Unreferenced DAT:      "); out_u32(totals.dat_unreferenced_records); out_nl();
        out_text("Validation errors:     "); out_u32(totals.validation_errors + mc.errors); out_nl();
        out_text("Backup folders ignored: "); out_u32(backups); out_nl();
    
        out_nl(); out_text(o.write_mode ? "==================== WRITE PLAN TOTALS =====================" :
                                             "================== PACKING PREVIEW TOTALS =================="); out_nl();
        out_text("Conferences needing action: "); out_u32(totals.conferences_needing_pack); out_nl();
        out_text("Conferences blocked:        "); out_u32(totals.conferences_blocked); out_nl();
        out_text("PTR records projected:      "); out_u32(totals.ptr_records); out_text(" -> "); out_u32(totals.projected_ptr_records); out_nl();
        out_text("IDX records projected:      "); out_u32(totals.idx_records); out_text(" -> "); out_u32(totals.projected_idx_records); out_nl();
        out_text("DAT records projected:      "); out_u32(totals.dat_records); out_text(" -> "); out_u32(totals.projected_dat_records); out_nl();
        out_text("DANGER records to clear:    "); out_u32(totals.preview_fix_danger); out_nl();
        out_text("Replies cleared after purge: "); out_u32(totals.preview_clear_deleted_parent); out_nl();
        out_text("Stale root metadata kept:   "); out_u32(totals.preview_stale_roots_preserved); out_nl();
        out_text("Current PTR/IDX/DAT bytes:  "); out_u64(totals.current_bytes); out_nl();
        out_text("Projected bytes:            "); out_u64(totals.projected_bytes); out_nl();
        out_text("Estimated bytes reclaimed:  "); out_u64(totals.reclaimed_bytes); out_nl();
    } else {
        print_concise_totals(&totals, mc.errors, backups, o.write_mode);
    }

    if (!o.write_mode) {
        if (totals.conferences_blocked) out_text("PREVIEW RESULT: BLOCKED conference(s) must not be written by Phase 1.");
        else out_text("PREVIEW RESULT: COMPLETE - no files were changed.");
        out_nl(); out_text("============================================================"); out_nl();
        safety_ok = SF_TRUE;
        if (totals.validation_errors + mc.errors) exit_code = 2;
        else if (totals.deleted || totals.danger || totals.orphan_replies || totals.root_without_child || totals.dat_overlap_records) exit_code = 1;
        else exit_code = 0;
        goto cleanup;
    }

    if (totals.validation_errors + mc.errors) {
        out_text("WRITE REFUSED: validation errors must be resolved first."); out_nl(); exit_code = 2; goto cleanup;
    }
    if (totals.conferences_blocked) {
        out_text("WRITE REFUSED: one or more selected conferences are blocked by conservative Phase-1 rules."); out_nl();
        exit_code = 2; goto cleanup;
    }
    if (!action_count) {
        out_text("WRITE RESULT: no selected conference needs a Phase-1 change; no backup or write performed."); out_nl();
        safety_ok = SF_TRUE; exit_code = 0; goto cleanup;
    }

    out_nl(); out_text("=================== BUILD AND VERIFY .NEW =================="); out_nl();
    for (i = 0; i < plan_count; ++i) if (plans[i].needs_action) {
        if (g_verbose) { out_text("Building CONF"); out_u32(plans[i].conf); out_text(" staged files..."); out_nl(); }
        if (!build_temp_conf(&plans[i])) {
            out_text("WRITE ERROR: failed while building staged files for CONF"); out_u32(plans[i].conf); out_text("."); out_nl();
            exit_code = 4; goto write_failure;
        }
        if (!validate_plan_files(&plans[i], SF_TRUE, SF_TRUE)) {
            out_text("WRITE ERROR: staged verification failed for CONF"); out_u32(plans[i].conf); out_text("."); out_nl();
            exit_code = 4; goto write_failure;
        }
        plans[i].temp_ready = SF_TRUE;
        if (g_verbose) { out_text("  CONF"); out_u32(plans[i].conf); out_text(" .NEW verification: PASS"); out_nl(); }
    }
    if (!g_verbose) { out_text("Staged build and verification: PASS ("); out_u32(action_count); out_text(" conference(s))"); out_nl(); }
    if (!safety_checkpoint(o.home, o.msgdir, "before backup")) { exit_code = 3; goto safety_abort_with_temps; }
    if (!snapshot_verify(&snaps)) { exit_code = 3; goto safety_abort_with_temps; }

    out_nl(); out_text("=================== VERIFIED BACKUP ========================"); out_nl();
    if (!create_backup_dir(o.home, backup_dir, sizeof(backup_dir))) {
        out_text("WRITE ERROR: could not create the timestamped backup directory."); out_nl(); exit_code = 4; goto write_failure;
    }
    out_label("Backup directory:"); out_text(backup_dir); out_nl();
    if (plat_is_file(mconf_path) && !backup_named_file(mconf_path, backup_dir, (char *)0, 0, SF_TRUE)) {
        out_text("WRITE ERROR: SFMCONF.DAT backup failed verification."); out_nl(); exit_code = 4; goto write_failure;
    }
    if (!backup_named_file(outbound_path, backup_dir, (char *)0, 0, SF_FALSE)) {
        out_text("WRITE ERROR: SFOUTBOUND.SEQ backup failed verification."); out_nl(); exit_code = 4; goto write_failure;
    }
    for (i = 0; i < plan_count; ++i) if (plans[i].needs_action) {
        if (!backup_plan(&plans[i], o.msgdir, backup_dir)) {
            out_text("WRITE ERROR: verified backup failed for CONF"); out_u32(plans[i].conf); out_text("."); out_nl();
            exit_code = 4; goto write_failure;
        }
    }
    out_text("Verified backup result: PASS"); out_nl();
    if (!safety_checkpoint(o.home, o.msgdir, "immediately before commit")) { exit_code = 3; goto safety_abort_with_temps; }
    if (!snapshot_verify(&snaps)) { exit_code = 3; goto safety_abort_with_temps; }

    out_nl(); out_text("======================= COMMIT ============================="); out_nl();
    for (i = 0; i < plan_count; ++i) if (plans[i].needs_action) {
        if (g_verbose) { out_text("Committing CONF"); out_u32(plans[i].conf); out_text("..."); out_nl(); }
        if (!commit_plan(&plans[i])) {
            out_text("WRITE ERROR: commit failed for CONF"); out_u32(plans[i].conf); out_text(". Starting rollback."); out_nl();
            exit_code = 4; goto rollback_all;
        }
        if (g_verbose) { out_text("  CONF"); out_u32(plans[i].conf); out_text(" commit: COMPLETE"); out_nl(); }
    }
    if (!g_verbose) { out_text("Commit: COMPLETE ("); out_u32(action_count); out_text(" conference(s))"); out_nl(); }
    write_committed = SF_TRUE;

    out_nl(); out_text("=================== POST-WRITE VERIFY ======================"); out_nl();
    if (!safety_checkpoint(o.home, o.msgdir, "after commit")) { exit_code = 4; goto rollback_all; }
    for (i = 0; i < plan_count; ++i) if (plans[i].needs_action) {
        if (!validate_plan_files(&plans[i], SF_FALSE, SF_FALSE)) {
            out_text("POST-WRITE ERROR: final structure/hash verification failed for CONF"); out_u32(plans[i].conf); out_text("."); out_nl();
            exit_code = 4; goto rollback_all;
        }
        if (g_verbose) { out_text("  CONF"); out_u32(plans[i].conf); out_text(" final verification: PASS"); out_nl(); }
    }
    if (!verify_postwrite_snapshot(&snaps, plans, plan_count)) { exit_code = 4; goto rollback_all; }
    if (!safety_checkpoint(o.home, o.msgdir, "final write verification")) { exit_code = 4; goto rollback_all; }
    if (!g_verbose) { out_text("Post-write verification: PASS"); out_nl(); }
    safety_ok = SF_TRUE;
    out_text(o.testcopy ? "WRITE RESULT: SUCCESS - changes committed and verified on the marked test copy." :
                              "WRITE RESULT: SUCCESS - changes committed and verified."); out_nl();
    out_label("Backup directory:"); out_text(backup_dir); out_nl();
    out_text("PUBLIC BETA: review the report and keep the verified backup until the BBS is confirmed healthy."); out_nl();
    exit_code = 0;
    goto cleanup;

rollback_all:
    out_nl(); out_text("======================= ROLLBACK ==========================="); out_nl();
    rollback_ok = SF_TRUE;
    for (i = plan_count; i > 0; --i) {
        sf_write_plan *p = &plans[i-1u];
        if (p->replaced_dat || p->replaced_ptr || p->replaced_idx) {
            out_text("Restoring CONF"); out_u32(p->conf); out_text(" from verified backup..."); out_nl();
            if (!rollback_plan(p)) { rollback_ok = SF_FALSE; out_text("  ROLLBACK FAILED"); out_nl(); }
            else { out_text("  rollback verification: PASS"); out_nl(); }
        }
    }
    write_committed = SF_FALSE;
    if (rollback_ok && snapshot_verify(&snaps)) out_text("ROLLBACK RESULT: originals restored and verified.");
    else { rollback_ok = SF_FALSE; out_text("ROLLBACK RESULT: INCOMPLETE - restore manually from the logged backup directory."); }
    out_nl();
    goto write_failure;

safety_abort_with_temps:
    out_nl(); out_text("===================== SAFETY ABORT ========================="); out_nl();
    out_text("Safety changed before commit. Original message-base files were not modified."); out_nl();
    out_text("Staged .NEW files will be removed."); out_nl();
    goto cleanup;

safety_abort:
    out_nl();
    out_text("===================== SAFETY ABORT ========================="); out_nl();
    out_text("No message-base file was opened for write or modified by SFPACK32."); out_nl();
    out_text("This operation did not complete as a verified consistent snapshot."); out_nl();
    out_text("============================================================"); out_nl();
    goto cleanup;

write_failure:
    if (!write_committed && exit_code == 4) {
        out_text("WRITE RESULT: FAILED");
        if (rollback_ok) out_text("; live-format originals are unchanged or were restored from backup.");
        else out_text("; manual restoration from the backup directory is required.");
        out_nl();
    }

cleanup:
    if (plans) {
        for (i = 0; i < plan_count; ++i) cleanup_plan_temps(&plans[i]);
    }
    if (run_lock_acquired) {
        if (plat_run_lock_release()) {
            out_text("Shared SFTOSS.BSY lock: RELEASED."); out_nl();
        } else {
            out_text("LOCK CLEANUP ERROR: SFTOSS.BSY could not be removed safely."); out_nl();
            out_text("Verify no SFPACK32 or SFToss32 process is active before removing it manually."); out_nl();
            exit_code = 4;
            safety_ok = SF_FALSE;
        }
    }
    if (report_started) {
        out_nl(); out_text("-------------------- RUN COMPLETE --------------------------"); out_nl();
        out_label("Finished:"); out_timestamp_now(); out_nl();
        out_label("Exit code:"); out_u32((sf_u32)exit_code); out_nl();
        out_label("Safety result:"); out_text(safety_ok ? "PASS" : (exit_code == 3 ? "ABORTED" : "NOT COMPLETED")); out_nl();
        if (backup_dir[0]) { out_label("Backup directory:"); out_text(backup_dir); out_nl(); }
        out_text("------------------------------------------------------------"); out_nl();
    }
    plat_free(plans);
    if (snaps_built) snapshot_free(&snaps);
    if (mc_loaded) free_mconf(&mc);
    if (log_open) plat_log_close();
    return exit_code;
}

#ifdef _WIN32

static int parse_windows_cmdline(char *cmd, char **argv, int max_args)
{
    int argc = 0; char *p = cmd;
    while (*p && argc < max_args) {
        char *dst; sf_bool quoted = SF_FALSE;
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;
        argv[argc++] = p; dst = p;
        while (*p) {
            if (*p == '"') { quoted = !quoted; ++p; continue; }
            if (!quoted && (*p == ' ' || *p == '\t')) break;
            *dst++ = *p++;
        }
        if (*p) {
            char *next = p;
            while (*next == ' ' || *next == '\t') ++next;
            *dst = 0;
            p = next;
        } else {
            *dst = 0;
        }
    }
    return argc;
}

static char g_cmdline[SF_CMDLINE_MAX];
static char *g_argv[SF_MAX_ARGS];

void __cdecl mainCRTStartup(void)
{
    char *raw = GetCommandLineA();
    sf_u32 i = 0; int argc, rc;
    while (raw[i] && i + 1u < sizeof(g_cmdline)) { g_cmdline[i] = raw[i]; ++i; }
    g_cmdline[i] = 0;
    argc = parse_windows_cmdline(g_cmdline, g_argv, SF_MAX_ARGS);
    rc = sfpack_main(argc, g_argv);
    ExitProcess((SF_DWORD)rc);
}

#else
int main(int argc, char **argv) { return sfpack_main(argc, argv); }
#endif

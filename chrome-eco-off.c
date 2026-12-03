// chrome-eco-off: 크롬(chrome.exe) 프로세스에 효율성 모드가 켜지면 0.1초 안에 다시 끈다.
// - 창 없이 백그라운드에서 조용히 동작
// - 한 번 더 실행하면 "끌까요?"를 물어보고 종료
// 윈도우 헤더 없이 빌드하기 위해 필요한 선언만 직접 적었다.

typedef unsigned long DWORD;
typedef unsigned long ULONG;
typedef long LONG;
typedef int BOOL;
typedef unsigned int UINT;
typedef unsigned short WCHAR;
typedef void *HANDLE;
typedef void *HWND;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long SIZE_T;

#define IMPORT __declspec(dllimport)
#define INVALID_HANDLE_VALUE ((HANDLE)(long long)-1)

typedef struct {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ProcessID;
    ULONG_PTR th32DefaultHeapID;
    DWORD th32ModuleID;
    DWORD cntThreads;
    DWORD th32ParentProcessID;
    LONG pcPriClassBase;
    DWORD dwFlags;
    WCHAR szExeFile[260];
} PROCESSENTRY32W;

typedef struct {
    ULONG Version;
    ULONG ControlMask;
    ULONG StateMask;
} PROCESS_POWER_THROTTLING_STATE;

IMPORT HANDLE CreateToolhelp32Snapshot(DWORD flags, DWORD pid);
IMPORT BOOL Process32FirstW(HANDLE snap, PROCESSENTRY32W *pe);
IMPORT BOOL Process32NextW(HANDLE snap, PROCESSENTRY32W *pe);
IMPORT HANDLE OpenProcess(DWORD access, BOOL inherit, DWORD pid);
IMPORT BOOL CloseHandle(HANDLE h);
IMPORT BOOL SetProcessInformation(HANDLE h, int infoClass, void *info, DWORD size);
IMPORT DWORD GetPriorityClass(HANDLE h);
IMPORT BOOL SetPriorityClass(HANDLE h, DWORD cls);
IMPORT HANDLE CreateEventW(void *sa, BOOL manualReset, BOOL initialState, const WCHAR *name);
IMPORT HANDLE OpenEventW(DWORD access, BOOL inherit, const WCHAR *name);
IMPORT BOOL SetEvent(HANDLE h);
IMPORT DWORD WaitForSingleObject(HANDLE h, DWORD ms);
IMPORT int lstrcmpiW(const WCHAR *a, const WCHAR *b);
IMPORT void ExitProcess(UINT code);
IMPORT HANDLE LoadLibraryW(const WCHAR *name);
IMPORT void *GetProcAddress(HANDLE module, const char *name);

// 메시지 창은 두 번째 실행 때만 필요하므로 user32.dll은 그때만 불러온다 (평소 메모리 절약)
typedef int (*MessageBoxW_t)(HWND hwnd, const WCHAR *text, const WCHAR *caption, UINT type);

#define TH32CS_SNAPPROCESS 0x00000002
#define PROCESS_SET_INFORMATION 0x0200
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#define EVENT_MODIFY_STATE 0x0002
#define ProcessPowerThrottling 4
#define PROCESS_POWER_THROTTLING_CURRENT_VERSION 1
#define PROCESS_POWER_THROTTLING_EXECUTION_SPEED 0x1
#define IDLE_PRIORITY_CLASS 0x40
#define NORMAL_PRIORITY_CLASS 0x20
#define WAIT_OBJECT_0 0
#define MB_YESNO 0x4
#define MB_ICONQUESTION 0x20
#define IDYES 6

#define FIX_INTERVAL_MS 100      // 찾아 둔 크롬 프로세스의 효율성 모드를 다시 끄는 간격
#define SCAN_EVERY_TICKS 10      // 새 크롬 프로세스 찾기: 100ms x 10 = 1초마다
#define MAX_PROCS 256
#define SYNCHRONIZE 0x00100000
#define WAIT_TIMEOUT 0x102

static const WCHAR EVENT_NAME[] = L"Local\\ChromeEcoOff_Exit";
static const WCHAR TARGET[] = L"chrome.exe";

// 컴파일러가 구조체 초기화에 memset을 쓸 수 있어서 직접 제공
void *memset(void *dst, int c, SIZE_T n) {
    volatile unsigned char *p = (volatile unsigned char *)dst;
    while (n--) *p++ = (unsigned char)c;
    return dst;
}

// 찾아 둔 크롬 프로세스 (핸들을 열어 두고 재사용해서 매번 찾지 않아도 됨)
static HANDLE g_handle[MAX_PROCS];
static DWORD g_pid[MAX_PROCS];
static int g_count = 0;

static void fix(HANDLE h) {
    // 효율성 모드(EcoQoS) 끄기: "실행 속도 제한을 직접 관리하고, 제한은 끈다"
    PROCESS_POWER_THROTTLING_STATE s;
    s.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    s.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    s.StateMask = 0;
    SetProcessInformation(h, ProcessPowerThrottling, &s, sizeof(s));

    // 효율성 모드는 우선순위도 "낮음(유휴)"으로 내리므로 보통으로 되돌림
    if (GetPriorityClass(h) == IDLE_PRIORITY_CLASS)
        SetPriorityClass(h, NORMAL_PRIORITY_CLASS);
}

static int known(DWORD pid) {
    for (int i = 0; i < g_count; i++)
        if (g_pid[i] == pid) return 1;
    return 0;
}

// 새로 생긴 크롬 프로세스를 목록에 추가
static void scan(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (g_count >= MAX_PROCS) break;
            if (lstrcmpiW(pe.szExeFile, TARGET) != 0 || known(pe.th32ProcessID)) continue;
            HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE,
                                   0, pe.th32ProcessID);
            if (!h) continue;
            g_handle[g_count] = h;
            g_pid[g_count] = pe.th32ProcessID;
            g_count++;
            fix(h);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
}

// 목록의 크롬 프로세스마다 효율성 모드 끄기, 종료된 프로세스는 목록에서 뺌
static void fix_all(void) {
    for (int i = 0; i < g_count;) {
        if (WaitForSingleObject(g_handle[i], 0) != WAIT_TIMEOUT) {
            CloseHandle(g_handle[i]);
            g_count--;
            g_handle[i] = g_handle[g_count];
            g_pid[i] = g_pid[g_count];
            continue;
        }
        fix(g_handle[i]);
        i++;
    }
}

void Start(void) {
    // 이미 실행 중이면 끌지 물어보고 종료
    HANDLE existing = OpenEventW(EVENT_MODIFY_STATE, 0, EVENT_NAME);
    if (existing) {
        HANDLE user32 = LoadLibraryW(L"user32.dll");
        MessageBoxW_t msgBox = user32 ? (MessageBoxW_t)GetProcAddress(user32, "MessageBoxW") : 0;
        if (msgBox && msgBox(0, L"크롬 효율성 모드 끄기가 이미 실행 중이에요.\n종료할까요?",
                             L"크롬 효율성 모드 끄기", MB_YESNO | MB_ICONQUESTION) == IDYES)
            SetEvent(existing);
        CloseHandle(existing);
        ExitProcess(0);
    }

    HANDLE quit = CreateEventW(0, 1, 0, EVENT_NAME);
    if (!quit) ExitProcess(1);

    for (unsigned tick = 0;; tick++) {
        if (tick % SCAN_EVERY_TICKS == 0) scan();
        fix_all();
        if (WaitForSingleObject(quit, FIX_INTERVAL_MS) == WAIT_OBJECT_0) break;
    }
    CloseHandle(quit);
    ExitProcess(0);
}

// chrome-eco-off: 크롬(chrome.exe) 프로세스에 효율성 모드가 켜지면 0.1초 안에 다시 끈다.
// - 창 없이 백그라운드에서 동작, 직접 실행하면 "켜졌어요" 창으로 알려 줌
// - 윈도우 시작 시 자동 실행 등록/해제 (HKCU Run 레지스트리, 관리자 권한 필요 없음)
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
typedef void *HKEY;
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
IMPORT DWORD GetModuleFileNameW(HANDLE module, WCHAR *buf, DWORD size);
IMPORT WCHAR *GetCommandLineW(void);
IMPORT HANDLE CreateThread(void *sa, SIZE_T stack, DWORD (*start)(void *), void *param, DWORD flags, DWORD *tid);

// 메시지 창(user32.dll)과 레지스트리(advapi32.dll)는 필요할 때만 불러온다.
// 윈도우 시작 시 자동 실행될 때는 둘 다 불러오지 않아서 kernel32.dll만으로 상주한다.
typedef int (*MessageBoxW_t)(HWND hwnd, const WCHAR *text, const WCHAR *caption, UINT type);
typedef LONG (*RegGetValueW_t)(HKEY key, const WCHAR *subKey, const WCHAR *value, DWORD flags, DWORD *type,
                               void *data, DWORD *size);
typedef LONG (*RegSetKeyValueW_t)(HKEY key, const WCHAR *subKey, const WCHAR *value, DWORD type, const void *data,
                                  DWORD size);
typedef LONG (*RegDeleteKeyValueW_t)(HKEY key, const WCHAR *subKey, const WCHAR *value);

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
#define MB_OK 0x0
#define MB_YESNO 0x4
#define MB_ICONWARNING 0x30
#define MB_ICONQUESTION 0x20
#define MB_ICONINFORMATION 0x40
#define IDYES 6
#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)(LONG)0x80000001) // 64비트에서는 부호 확장된 값
#define RRF_RT_REG_SZ 0x2
#define REG_SZ 1
#define ERROR_SUCCESS 0
#define PATH_MAX_CHARS 1024

#define FIX_INTERVAL_MS 100      // 찾아 둔 크롬 프로세스의 효율성 모드를 다시 끄는 간격
#define SCAN_EVERY_TICKS 10      // 새 크롬 프로세스 찾기: 100ms x 10 = 1초마다
#define MAX_PROCS 256
#define SYNCHRONIZE 0x00100000
#define WAIT_TIMEOUT 0x102

static const WCHAR EVENT_NAME[] = L"Local\\ChromeEcoOff_Exit";
static const WCHAR TARGET[] = L"chrome.exe";
static const WCHAR TITLE[] = L"크롬 효율성 모드 끄기";
static const WCHAR RUN_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const WCHAR RUN_NAME[] = L"chrome-eco-off";
static const WCHAR AUTOSTART_ARG[] = L"/autostart"; // 자동 실행으로 켜졌다는 표시 (이때는 알림 없이 조용히)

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

// ---- 알림 창 / 자동 실행 등록 ----

typedef struct {
    RegGetValueW_t get;
    RegSetKeyValueW_t set;
    RegDeleteKeyValueW_t del;
} Reg;

static WCHAR g_runCmd[PATH_MAX_CHARS + 16]; // 레지스트리에 넣을 값: "exe 경로" /autostart
static DWORD g_runCmdLen = 0;

static MessageBoxW_t load_msgbox(void) {
    HANDLE user32 = LoadLibraryW(L"user32.dll");
    return user32 ? (MessageBoxW_t)GetProcAddress(user32, "MessageBoxW") : 0;
}

static int load_reg(Reg *r) {
    HANDLE advapi = LoadLibraryW(L"advapi32.dll");
    if (!advapi) return 0;
    r->get = (RegGetValueW_t)GetProcAddress(advapi, "RegGetValueW");
    r->set = (RegSetKeyValueW_t)GetProcAddress(advapi, "RegSetKeyValueW");
    r->del = (RegDeleteKeyValueW_t)GetProcAddress(advapi, "RegDeleteKeyValueW");
    return r->get && r->set && r->del;
}

// 명령줄에 /autostart 가 있는지 (대소문자 무시)
static int has_autostart_arg(void) {
    const WCHAR *cmd = GetCommandLineW();
    for (; *cmd; cmd++) {
        int i = 0;
        for (; AUTOSTART_ARG[i]; i++) {
            WCHAR c = cmd[i];
            if (c >= L'A' && c <= L'Z') c = (WCHAR)(c + 32);
            if (c != AUTOSTART_ARG[i]) break;
        }
        if (!AUTOSTART_ARG[i]) return 1;
    }
    return 0;
}

// 지금 실행 중인 exe 경로로 "경로" /autostart 문자열을 만든다
static int make_run_cmd(void) {
    WCHAR path[PATH_MAX_CHARS];
    DWORD n = GetModuleFileNameW(0, path, PATH_MAX_CHARS);
    if (n == 0 || n >= PATH_MAX_CHARS) return 0; // 경로가 너무 길면 등록하지 않음
    DWORD k = 0;
    g_runCmd[k++] = L'"';
    for (DWORD i = 0; i < n; i++) g_runCmd[k++] = path[i];
    g_runCmd[k++] = L'"';
    g_runCmd[k++] = L' ';
    for (int i = 0; AUTOSTART_ARG[i]; i++) g_runCmd[k++] = AUTOSTART_ARG[i];
    g_runCmd[k] = 0;
    g_runCmdLen = k;
    return 1;
}

// 0: 등록 안 됨, 1: 이 exe로 등록됨, 2: 다른 위치의 exe로 등록됨
static int run_state(const Reg *r) {
    WCHAR cur[PATH_MAX_CHARS + 16];
    DWORD size = sizeof(cur);
    LONG err = r->get(HKEY_CURRENT_USER, RUN_KEY, RUN_NAME, RRF_RT_REG_SZ, 0, cur, &size);
    if (err != ERROR_SUCCESS) {
        // 값은 있는데 버퍼보다 길면 다른 exe로 본다
        return r->get(HKEY_CURRENT_USER, RUN_KEY, RUN_NAME, RRF_RT_REG_SZ, 0, 0, 0) == ERROR_SUCCESS ? 2 : 0;
    }
    return lstrcmpiW(cur, g_runCmd) == 0 ? 1 : 2;
}

// 직접 실행했을 때 "켜졌어요"를 알리고, 자동 실행이 등록 안 되어 있으면 등록할지 묻는다.
// 별도 스레드에서 돌려서 창이 떠 있는 동안에도 효율성 모드 끄기는 바로 동작한다.
static DWORD notify_started(void *unused) {
    (void)unused;
    MessageBoxW_t box = load_msgbox();
    if (!box) return 0;

    Reg reg;
    int state = (make_run_cmd() && load_reg(&reg)) ? run_state(&reg) : 1; // 레지스트리를 못 쓰면 묻지 않음
    if (state == 1) {
        box(0, L"크롬 효율성 모드 끄기가 켜졌어요.", TITLE, MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    const WCHAR *ask = state == 0
        ? L"크롬 효율성 모드 끄기가 켜졌어요.\n\n윈도우를 시작할 때 자동으로 켤까요?"
        : L"크롬 효율성 모드 끄기가 켜졌어요.\n\n다른 위치의 exe가 자동 실행으로 등록되어 있어요.\n이 exe로 바꿀까요?";
    if (box(0, ask, TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;

    if (reg.set(HKEY_CURRENT_USER, RUN_KEY, RUN_NAME, REG_SZ, g_runCmd, (g_runCmdLen + 1) * sizeof(WCHAR)) ==
        ERROR_SUCCESS)
        box(0, L"윈도우를 시작할 때 자동으로 켜지도록 등록했어요.\n\n"
               L"exe를 다른 폴더로 옮기면 옮긴 exe를 한 번 실행해서 다시 등록해 주세요.\n"
               L"해제하려면 한 번 더 실행해서 종료할 때 선택하면 돼요.",
            TITLE, MB_OK | MB_ICONINFORMATION);
    else
        box(0, L"자동 실행 등록에 실패했어요.", TITLE, MB_OK | MB_ICONWARNING);
    return 0;
}

// 이미 실행 중일 때: 종료할지 묻고, 종료하면 자동 실행도 해제할지 묻는다
static void ask_quit(HANDLE existing) {
    MessageBoxW_t box = load_msgbox();
    if (!box) return;
    if (box(0, L"크롬 효율성 모드 끄기가 이미 실행 중이에요.\n종료할까요?", TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    SetEvent(existing);

    Reg reg;
    if (!load_reg(&reg)) return;
    if (reg.get(HKEY_CURRENT_USER, RUN_KEY, RUN_NAME, RRF_RT_REG_SZ, 0, 0, 0) != ERROR_SUCCESS) return;
    if (box(0, L"종료했어요.\n\n윈도우를 시작할 때 자동으로 켜는 것도 해제할까요?", TITLE,
            MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    if (reg.del(HKEY_CURRENT_USER, RUN_KEY, RUN_NAME) == ERROR_SUCCESS)
        box(0, L"자동 실행을 해제했어요.", TITLE, MB_OK | MB_ICONINFORMATION);
    else
        box(0, L"자동 실행 해제에 실패했어요.", TITLE, MB_OK | MB_ICONWARNING);
}

void Start(void) {
    // 이미 실행 중이면 끌지 물어보고 종료
    HANDLE existing = OpenEventW(EVENT_MODIFY_STATE, 0, EVENT_NAME);
    if (existing) {
        ask_quit(existing);
        CloseHandle(existing);
        ExitProcess(0);
    }

    HANDLE quit = CreateEventW(0, 1, 0, EVENT_NAME);
    if (!quit) ExitProcess(1);

    // 직접 실행했으면 켜졌다고 알림 (자동 실행일 때는 조용히)
    if (!has_autostart_arg()) {
        HANDLE t = CreateThread(0, 0, notify_started, 0, 0, 0);
        if (t) CloseHandle(t);
    }

    for (unsigned tick = 0;; tick++) {
        if (tick % SCAN_EVERY_TICKS == 0) scan();
        fix_all();
        if (WaitForSingleObject(quit, FIX_INTERVAL_MS) == WAIT_OBJECT_0) break;
    }
    CloseHandle(quit);
    ExitProcess(0);
}

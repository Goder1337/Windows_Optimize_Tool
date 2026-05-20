#include <windows.h>
#include <commctrl.h>
#include <aclapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <sstream>
#include <cwctype>

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "Advapi32.lib")

namespace {

constexpr int IDC_LANGUAGE = 1001;
constexpr int IDC_DISABLE = 1002;
constexpr int IDC_ENABLE = 1003;
constexpr int IDC_STATUS = 1004;
constexpr int IDC_LOG = 1005;
constexpr int IDC_TITLE = 1006;
constexpr int IDC_HINT = 1007;
constexpr int IDC_LANGUAGE_LABEL = 1008;
constexpr int IDC_BADGE = 1009;
constexpr int IDC_DEFENDER_BADGE = 1010;
constexpr int IDC_DEFENDER_DISABLE = 1011;
constexpr int IDC_DEFENDER_ENABLE = 1012;
constexpr int IDC_DEFENDER_STATUS = 1013;
constexpr int IDC_CLEANUP_BADGE = 1014;
constexpr int IDC_CLEANUP = 1015;

HWND gMain = nullptr;
HWND gLanguage = nullptr;
HWND gTitle = nullptr;
HWND gHint = nullptr;
HWND gLanguageLabel = nullptr;
HWND gBadge = nullptr;
HWND gDefenderBadge = nullptr;
HWND gDisable = nullptr;
HWND gEnable = nullptr;
HWND gStatus = nullptr;
HWND gDefenderDisable = nullptr;
HWND gDefenderEnable = nullptr;
HWND gDefenderStatus = nullptr;
HWND gCleanupBadge = nullptr;
HWND gCleanup = nullptr;
HWND gLog = nullptr;
HFONT gFont = nullptr;
HFONT gTitleFont = nullptr;
HFONT gSmallFont = nullptr;
HFONT gButtonFont = nullptr;
HFONT gLogFont = nullptr;
HBRUSH gWindowBrush = nullptr;
HBRUSH gEditBrush = nullptr;
HBRUSH gHeroBrush = nullptr;
HBRUSH gCardBrush = nullptr;
bool gChinese = true;

HMENU ControlId(int id) {
    return reinterpret_cast<HMENU>(static_cast<INT_PTR>(id));
}

const wchar_t* kServices[] = {
    L"wuauserv",
    L"bits",
    L"UsoSvc",
    L"WaaSMedicSvc"
};

const wchar_t* kDefenderService = L"WinDefend";

struct Texts {
    const wchar_t* windowTitle;
    const wchar_t* title;
    const wchar_t* hint;
    const wchar_t* language;
    const wchar_t* disable;
    const wchar_t* enable;
    const wchar_t* status;
    const wchar_t* defenderDisable;
    const wchar_t* defenderEnable;
    const wchar_t* defenderStatus;
    const wchar_t* cleanup;
    const wchar_t* ready;
    const wchar_t* disabling;
    const wchar_t* enabling;
    const wchar_t* checking;
    const wchar_t* disablingDefender;
    const wchar_t* enablingDefender;
    const wchar_t* checkingDefender;
    const wchar_t* cleaningJunk;
    const wchar_t* updateDisabled;
    const wchar_t* updatePartlyDisabled;
    const wchar_t* updateEnabled;
    const wchar_t* defenderDisabled;
    const wchar_t* defenderPartlyDisabled;
    const wchar_t* defenderEnabled;
    const wchar_t* defenderUnavailable;
    const wchar_t* cleanupReady;
    const wchar_t* currentStatePrefix;
    const wchar_t* doneDisable;
    const wchar_t* doneEnable;
    const wchar_t* doneDefenderDisable;
    const wchar_t* doneDefenderEnable;
    const wchar_t* doneCleanup;
    const wchar_t* restart;
    const wchar_t* missingService;
    const wchar_t* openScmFailed;
    const wchar_t* policyRemoved;
    const wchar_t* pauseRemoved;
    const wchar_t* defenderPolicyRemoved;
    const wchar_t* notAdmin;
};

const Texts zh = {
    L"Windows 虚拟机控制工具",
    L"Windows 虚拟机控制工具",
    L"用于个人虚拟机/测试环境。需要管理员权限运行。",
    L"语言",
    L"关闭更新",
    L"恢复更新",
    L"更新状态",
    L"关闭 Defender",
    L"启用 Defender",
    L"Defender 状态",
    L"清理垃圾文件",
    L"就绪。",
    L"正在关闭 Windows Update...",
    L"正在恢复 Windows Update...",
    L"正在读取更新状态...",
    L"正在关闭 Windows Defender...",
    L"正在启用 Windows Defender...",
    L"正在读取 Defender 状态...",
    L"正在清理系统垃圾和缓存文件...",
    L"Windows 系统更新当前处于关闭状态。",
    L"Windows 系统更新当前处于部分关闭状态。",
    L"Windows 系统更新当前未关闭。",
    L"Windows Defender 当前处于关闭状态。",
    L"Windows Defender 当前处于部分关闭状态。",
    L"Windows Defender 当前未关闭。",
    L"当前系统没有检测到 Windows Defender 服务。",
    L"垃圾清理就绪。",
    L"当前判断",
    L"已尽可能关闭本机 Windows Update。",
    L"已恢复 Windows Update 默认可用状态。",
    L"已写入 Windows Defender 关闭策略并尝试禁用服务。",
    L"已删除 Windows Defender 关闭策略并尝试启用服务。",
    L"垃圾清理完成。部分被占用或受保护的文件可能已跳过。",
    L"建议重启虚拟机，让服务和设置界面完全刷新。",
    L"服务不存在",
    L"无法打开服务管理器，请确认以管理员身份运行。",
    L"已删除本地 Windows Update 策略覆盖。",
    L"已删除本地暂停更新设置。",
    L"已删除本地 Windows Defender 策略覆盖。",
    L"请以管理员身份运行本程序。"
};

const Texts en = {
    L"Windows VM Control Tool",
    L"Windows VM Control Tool",
    L"VM/test environment. Administrator rights required.",
    L"Language",
    L"Disable Updates",
    L"Restore Updates",
    L"Update Status",
    L"Disable Defender",
    L"Enable Defender",
    L"Defender Status",
    L"Clean Junk Files",
    L"Ready.",
    L"Disabling Windows Update...",
    L"Restoring Windows Update...",
    L"Reading update status...",
    L"Disabling Windows Defender...",
    L"Enabling Windows Defender...",
    L"Reading Defender status...",
    L"Cleaning system junk and cache files...",
    L"Windows Update is currently disabled.",
    L"Windows Update is currently partly disabled.",
    L"Windows Update is currently not disabled.",
    L"Windows Defender is currently disabled.",
    L"Windows Defender is currently partly disabled.",
    L"Windows Defender is currently not disabled.",
    L"Windows Defender service was not detected on this system.",
    L"Cleanup is ready.",
    L"Current assessment",
    L"Windows Update has been disabled as far as local services/policies allow.",
    L"Windows Update has been restored to a usable default state.",
    L"Windows Defender disable policies were written and the service was disabled if possible.",
    L"Windows Defender disable policies were removed and the service was enabled if possible.",
    L"Cleanup completed. Some locked or protected files may have been skipped.",
    L"Restart the VM so services and Settings UI can refresh fully.",
    L"Service missing",
    L"Could not open Service Control Manager. Run as Administrator.",
    L"Removed local Windows Update policy overrides.",
    L"Removed local pause update settings.",
    L"Removed local Windows Defender policy overrides.",
    L"Please run this program as Administrator."
};

const Texts& T() {
    return gChinese ? zh : en;
}

COLORREF Rgb(int r, int g, int b) {
    return RGB(r, g, b);
}

std::wstring LastErrorText(DWORD error) {
    if (error == 0) {
        return L"OK";
    }

    wchar_t* buffer = nullptr;
    const DWORD size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer),
        0,
        nullptr);

    std::wstring text = size && buffer ? buffer : L"Unknown error";
    if (buffer) {
        LocalFree(buffer);
    }

    while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L' ')) {
        text.pop_back();
    }
    return text;
}

void AppendLog(const std::wstring& text) {
    const int len = GetWindowTextLengthW(gLog);
    SendMessageW(gLog, EM_SETSEL, len, len);
    SendMessageW(gLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(gLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(L"\r\n"));
}

void ClearLog() {
    SetWindowTextW(gLog, L"");
}

bool IsAdministrator() {
    BOOL isAdmin = FALSE;
    PSID adminGroup = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;

    if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID,
        DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }

    return isAdmin == TRUE;
}

bool EnablePrivilege(const wchar_t* privilegeName) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        AppendLog(std::wstring(L"OpenProcessToken failed: ") + LastErrorText(GetLastError()));
        return false;
    }

    TOKEN_PRIVILEGES privileges = {};
    privileges.PrivilegeCount = 1;
    privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (!LookupPrivilegeValueW(nullptr, privilegeName, &privileges.Privileges[0].Luid)) {
        AppendLog(std::wstring(L"LookupPrivilegeValue failed: ") + LastErrorText(GetLastError()));
        CloseHandle(token);
        return false;
    }

    AdjustTokenPrivileges(token, FALSE, &privileges, sizeof(privileges), nullptr, nullptr);
    const DWORD error = GetLastError();
    CloseHandle(token);

    if (error != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"AdjustTokenPrivileges failed: ") + LastErrorText(error));
        return false;
    }
    return true;
}

bool GrantAdministratorsServiceKeyAccess(const wchar_t* serviceName) {
    EnablePrivilege(SE_TAKE_OWNERSHIP_NAME);
    EnablePrivilege(SE_RESTORE_NAME);

    std::wstring subkey = std::wstring(L"SYSTEM\\CurrentControlSet\\Services\\") + serviceName;
    HKEY key = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;
    PSID administrators = nullptr;

    if (!AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID,
        DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &administrators)) {
        AppendLog(std::wstring(L"Administrator SID build failed: ") + LastErrorText(GetLastError()));
        return false;
    }

    LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, subkey.c_str(), 0, WRITE_OWNER, &key);
    if (result == ERROR_SUCCESS) {
        SECURITY_DESCRIPTOR descriptor = {};
        if (InitializeSecurityDescriptor(&descriptor, SECURITY_DESCRIPTOR_REVISION) &&
            SetSecurityDescriptorOwner(&descriptor, administrators, FALSE)) {
            RegSetKeySecurity(key, OWNER_SECURITY_INFORMATION, &descriptor);
        }
        RegCloseKey(key);
    }

    PACL oldDacl = nullptr;
    PSECURITY_DESCRIPTOR securityDescriptor = nullptr;
    std::wstring objectName = std::wstring(L"MACHINE\\") + subkey;

    DWORD securityResult = GetNamedSecurityInfoW(
        const_cast<LPWSTR>(objectName.c_str()),
        SE_REGISTRY_KEY,
        DACL_SECURITY_INFORMATION,
        nullptr,
        nullptr,
        &oldDacl,
        nullptr,
        &securityDescriptor);

    if (securityResult != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"WaaSMedicSvc ACL read failed: ") + LastErrorText(securityResult));
        FreeSid(administrators);
        return false;
    }

    EXPLICIT_ACCESSW access = {};
    access.grfAccessPermissions = KEY_QUERY_VALUE | KEY_SET_VALUE | READ_CONTROL;
    access.grfAccessMode = GRANT_ACCESS;
    access.grfInheritance = NO_INHERITANCE;
    access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    access.Trustee.TrusteeType = TRUSTEE_IS_GROUP;
    access.Trustee.ptstrName = reinterpret_cast<LPWSTR>(administrators);

    PACL newDacl = nullptr;
    securityResult = SetEntriesInAclW(1, &access, oldDacl, &newDacl);
    if (securityResult != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"WaaSMedicSvc ACL build failed: ") + LastErrorText(securityResult));
        if (securityDescriptor) {
            LocalFree(securityDescriptor);
        }
        FreeSid(administrators);
        return false;
    }

    securityResult = SetNamedSecurityInfoW(
        const_cast<LPWSTR>(objectName.c_str()),
        SE_REGISTRY_KEY,
        DACL_SECURITY_INFORMATION,
        nullptr,
        nullptr,
        newDacl,
        nullptr);

    if (newDacl) {
        LocalFree(newDacl);
    }
    if (securityDescriptor) {
        LocalFree(securityDescriptor);
    }
    FreeSid(administrators);

    if (securityResult != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"WaaSMedicSvc ACL write failed: ") + LastErrorText(securityResult));
        return false;
    }

    return true;
}

bool SetServiceStartValueInRegistry(const wchar_t* serviceName, DWORD startValue) {
    std::wstring subkey = std::wstring(L"SYSTEM\\CurrentControlSet\\Services\\") + serviceName;
    HKEY key = nullptr;
    LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, subkey.c_str(), 0, KEY_SET_VALUE, &key);

    if (result == ERROR_ACCESS_DENIED && wcscmp(serviceName, L"WaaSMedicSvc") == 0) {
        AppendLog(L"WaaSMedicSvc: access denied by normal registry write, trying advanced ACL fallback...");
        if (GrantAdministratorsServiceKeyAccess(serviceName)) {
            result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, subkey.c_str(), 0, KEY_SET_VALUE, &key);
        }
    }

    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(serviceName) + L": registry start write open failed - " + LastErrorText(result));
        return false;
    }

    result = RegSetValueExW(key, L"Start", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&startValue), sizeof(startValue));
    RegCloseKey(key);

    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(serviceName) + L": registry Start write failed - " + LastErrorText(result));
        return false;
    }

    std::wstringstream ss;
    ss << serviceName << L": registry Start set to " << startValue;
    AppendLog(ss.str());
    return true;
}

bool OpenServiceHandle(SC_HANDLE scm, const wchar_t* name, DWORD access, SC_HANDLE& service) {
    service = OpenServiceW(scm, name, access);
    if (!service) {
        const DWORD error = GetLastError();
        std::wstringstream ss;
        ss << name << L": ";
        if (error == ERROR_SERVICE_DOES_NOT_EXIST) {
            ss << T().missingService;
        }
        else {
            ss << LastErrorText(error);
        }
        AppendLog(ss.str());
        return false;
    }
    return true;
}

void StopServiceByName(SC_HANDLE scm, const wchar_t* name) {
    SC_HANDLE service = nullptr;
    if (!OpenServiceHandle(scm, name, SERVICE_STOP | SERVICE_QUERY_STATUS, service)) {
        return;
    }

    SERVICE_STATUS_PROCESS status = {};
    DWORD needed = 0;
    if (QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>(&status), sizeof(status), &needed)) {
        if (status.dwCurrentState != SERVICE_STOPPED && status.dwCurrentState != SERVICE_STOP_PENDING) {
            SERVICE_STATUS stopStatus = {};
            if (ControlService(service, SERVICE_CONTROL_STOP, &stopStatus)) {
                std::wstringstream ss;
                ss << name << L": stopped";
                AppendLog(ss.str());
            }
            else {
                std::wstringstream ss;
                ss << name << L": stop failed - " << LastErrorText(GetLastError());
                AppendLog(ss.str());
            }
        }
    }

    CloseServiceHandle(service);
}

void StartServiceByName(SC_HANDLE scm, const wchar_t* name) {
    SC_HANDLE service = nullptr;
    if (!OpenServiceHandle(scm, name, SERVICE_START | SERVICE_QUERY_STATUS, service)) {
        return;
    }

    if (StartServiceW(service, 0, nullptr)) {
        std::wstringstream ss;
        ss << name << L": started";
        AppendLog(ss.str());
    }
    else {
        const DWORD error = GetLastError();
        if (error != ERROR_SERVICE_ALREADY_RUNNING) {
            std::wstringstream ss;
            ss << name << L": start failed - " << LastErrorText(error);
            AppendLog(ss.str());
        }
    }

    CloseServiceHandle(service);
}

DWORD RegistryStartValueFromServiceStartup(DWORD startupType) {
    switch (startupType) {
    case SERVICE_AUTO_START:
        return 2;
    case SERVICE_DEMAND_START:
        return 3;
    case SERVICE_DISABLED:
        return 4;
    default:
        return 3;
    }
}

void SetServiceStartup(SC_HANDLE scm, const wchar_t* name, DWORD startupType) {
    SC_HANDLE service = OpenServiceW(scm, name, SERVICE_CHANGE_CONFIG);
    if (!service) {
        const DWORD error = GetLastError();
        std::wstringstream ss;
        ss << name << L": startup open failed - ";
        if (error == ERROR_SERVICE_DOES_NOT_EXIST) {
            ss << T().missingService;
        }
        else {
            ss << LastErrorText(error);
        }
        AppendLog(ss.str());

        if (wcscmp(name, L"WaaSMedicSvc") == 0 && error == ERROR_ACCESS_DENIED) {
            SetServiceStartValueInRegistry(name, RegistryStartValueFromServiceStartup(startupType));
        }
        return;
    }

    if (ChangeServiceConfigW(service, SERVICE_NO_CHANGE, startupType, SERVICE_NO_CHANGE,
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr)) {
        std::wstringstream ss;
        ss << name << L": startup changed";
        AppendLog(ss.str());
    }
    else {
        const DWORD error = GetLastError();
        std::wstringstream ss;
        ss << name << L": startup change failed - " << LastErrorText(error);
        AppendLog(ss.str());

        if (wcscmp(name, L"WaaSMedicSvc") == 0 && error == ERROR_ACCESS_DENIED) {
            SetServiceStartValueInRegistry(name, RegistryStartValueFromServiceStartup(startupType));
        }
    }

    CloseServiceHandle(service);
}

bool SetDword(HKEY root, const wchar_t* subkey, const wchar_t* name, DWORD value) {
    HKEY key = nullptr;
    DWORD disposition = 0;
    LONG result = RegCreateKeyExW(root, subkey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, &disposition);
    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"Registry write failed: ") + LastErrorText(result));
        return false;
    }

    result = RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
    RegCloseKey(key);
    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"Registry value failed: ") + LastErrorText(result));
        return false;
    }
    return true;
}

bool SetString(HKEY root, const wchar_t* subkey, const wchar_t* name, const std::wstring& value) {
    HKEY key = nullptr;
    DWORD disposition = 0;
    LONG result = RegCreateKeyExW(root, subkey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, &disposition);
    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"Registry write failed: ") + LastErrorText(result));
        return false;
    }

    result = RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    if (result != ERROR_SUCCESS) {
        AppendLog(std::wstring(L"Registry value failed: ") + LastErrorText(result));
        return false;
    }
    return true;
}

void DeleteValueIfExists(HKEY root, const wchar_t* subkey, const wchar_t* name) {
    HKEY key = nullptr;
    LONG result = RegOpenKeyExW(root, subkey, 0, KEY_SET_VALUE, &key);
    if (result != ERROR_SUCCESS) {
        return;
    }
    RegDeleteValueW(key, name);
    RegCloseKey(key);
}

std::wstring TrimTrailingSlash(std::wstring path) {
    while (path.size() > 3 && (path.back() == L'\\' || path.back() == L'/')) {
        path.pop_back();
    }
    return path;
}

std::wstring ToUpperCopy(std::wstring value) {
    for (wchar_t& ch : value) {
        ch = static_cast<wchar_t>(towupper(ch));
    }
    return value;
}

std::wstring FullPathOf(const std::wstring& path) {
    wchar_t buffer[MAX_PATH] = {};
    DWORD length = GetFullPathNameW(path.c_str(), MAX_PATH, buffer, nullptr);
    if (length == 0 || length >= MAX_PATH) {
        return path;
    }
    return TrimTrailingSlash(buffer);
}

bool IsSafeCleanupPath(const std::wstring& path) {
    const std::wstring full = ToUpperCopy(FullPathOf(path));
    if (full.size() < 7) {
        return false;
    }

    if (full.size() == 3 && full[1] == L':' && full[2] == L'\\') {
        return false;
    }

    wchar_t windowsDir[MAX_PATH] = {};
    wchar_t systemDir[MAX_PATH] = {};
    GetWindowsDirectoryW(windowsDir, MAX_PATH);
    GetSystemDirectoryW(systemDir, MAX_PATH);

    const std::wstring windowsFull = ToUpperCopy(FullPathOf(windowsDir));
    const std::wstring systemFull = ToUpperCopy(FullPathOf(systemDir));
    return full != windowsFull && full != systemFull;
}

std::wstring FormatBytes(ULONGLONG bytes) {
    std::wstringstream ss;
    if (bytes >= 1024ull * 1024ull * 1024ull) {
        ss.setf(std::ios::fixed);
        ss.precision(2);
        ss << static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0) << L" GB";
    }
    else if (bytes >= 1024ull * 1024ull) {
        ss.setf(std::ios::fixed);
        ss.precision(2);
        ss << static_cast<double>(bytes) / (1024.0 * 1024.0) << L" MB";
    }
    else if (bytes >= 1024ull) {
        ss.setf(std::ios::fixed);
        ss.precision(2);
        ss << static_cast<double>(bytes) / 1024.0 << L" KB";
    }
    else {
        ss << bytes << L" bytes";
    }
    return ss.str();
}

ULONGLONG FileSizeFromFindData(const WIN32_FIND_DATAW& data) {
    ULARGE_INTEGER size = {};
    size.HighPart = data.nFileSizeHigh;
    size.LowPart = data.nFileSizeLow;
    return size.QuadPart;
}

void DeleteDirectoryTree(const std::wstring& path, ULONGLONG& bytesDeleted, int& filesDeleted, int& skipped) {
    std::wstring search = path + L"\\*";
    WIN32_FIND_DATAW data = {};
    HANDLE find = FindFirstFileW(search.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
        skipped++;
        return;
    }

    do {
        if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0) {
            continue;
        }

        std::wstring item = path + L"\\" + data.cFileName;
        const DWORD attributes = data.dwFileAttributes;
        if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            skipped++;
            continue;
        }

        if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            DeleteDirectoryTree(item, bytesDeleted, filesDeleted, skipped);
            SetFileAttributesW(item.c_str(), FILE_ATTRIBUTE_NORMAL);
            if (!RemoveDirectoryW(item.c_str())) {
                skipped++;
            }
        }
        else {
            const ULONGLONG size = FileSizeFromFindData(data);
            SetFileAttributesW(item.c_str(), FILE_ATTRIBUTE_NORMAL);
            if (DeleteFileW(item.c_str())) {
                bytesDeleted += size;
                filesDeleted++;
            }
            else {
                skipped++;
            }
        }
    } while (FindNextFileW(find, &data));

    FindClose(find);
}

void CleanDirectoryContents(const std::wstring& label, const std::wstring& path, ULONGLONG& bytesDeleted, int& filesDeleted, int& skipped) {
    const std::wstring full = FullPathOf(path);
    std::wstringstream start;
    start << label << L": " << full;
    AppendLog(start.str());

    DWORD attributes = GetFileAttributesW(full.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        AppendLog(L"  skipped: folder not found");
        skipped++;
        return;
    }

    if (!IsSafeCleanupPath(full)) {
        AppendLog(L"  skipped: unsafe cleanup path");
        skipped++;
        return;
    }

    DeleteDirectoryTree(full, bytesDeleted, filesDeleted, skipped);
}

std::wstring GetKnownFolderPath(int csidl) {
    wchar_t path[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, csidl, nullptr, SHGFP_TYPE_CURRENT, path))) {
        return path;
    }
    return L"";
}

std::wstring CurrentUtcIsoTime() {
    SYSTEMTIME st = {};
    GetSystemTime(&st);
    wchar_t buffer[32] = {};
    swprintf_s(buffer, L"%04u-%02u-%02uT%02u:%02u:%02uZ",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buffer;
}

void DisableUpdates() {
    ClearLog();
    AppendLog(T().disabling);

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    for (const auto service : kServices) {
        StopServiceByName(scm, service);
        SetServiceStartup(scm, service, SERVICE_DISABLED);
    }

    CloseServiceHandle(scm);

    const wchar_t* au = L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU";
    SetDword(HKEY_LOCAL_MACHINE, au, L"NoAutoUpdate", 1);
    SetDword(HKEY_LOCAL_MACHINE, au, L"AUOptions", 2);

    const wchar_t* ux = L"SOFTWARE\\Microsoft\\WindowsUpdate\\UX\\Settings";
    const std::wstring now = CurrentUtcIsoTime();
    SetDword(HKEY_LOCAL_MACHINE, ux, L"FlightSettingsMaxPauseDays", 3650);
    SetString(HKEY_LOCAL_MACHINE, ux, L"PauseFeatureUpdatesStartTime", now);
    SetString(HKEY_LOCAL_MACHINE, ux, L"PauseQualityUpdatesStartTime", now);

    AppendLog(T().doneDisable);
    AppendLog(T().restart);
}

void EnableUpdates() {
    ClearLog();
    AppendLog(T().enabling);

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    SetServiceStartup(scm, L"wuauserv", SERVICE_DEMAND_START);
    SetServiceStartup(scm, L"bits", SERVICE_AUTO_START);
    SetServiceStartup(scm, L"UsoSvc", SERVICE_DEMAND_START);
    SetServiceStartup(scm, L"WaaSMedicSvc", SERVICE_DEMAND_START);

    const wchar_t* au = L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU";
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, au, L"NoAutoUpdate");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, au, L"AUOptions");
    AppendLog(T().policyRemoved);

    const wchar_t* ux = L"SOFTWARE\\Microsoft\\WindowsUpdate\\UX\\Settings";
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, ux, L"FlightSettingsMaxPauseDays");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, ux, L"PauseFeatureUpdatesStartTime");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, ux, L"PauseQualityUpdatesStartTime");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, ux, L"PauseFeatureUpdatesEndTime");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, ux, L"PauseQualityUpdatesEndTime");
    AppendLog(T().pauseRemoved);

    StartServiceByName(scm, L"bits");
    StartServiceByName(scm, L"wuauserv");

    CloseServiceHandle(scm);

    AppendLog(T().doneEnable);
    AppendLog(T().restart);
}

bool ReadDwordValue(HKEY root, const wchar_t* subkey, const wchar_t* name, DWORD& value) {
    DWORD size = sizeof(value);
    LONG result = RegGetValueW(root, subkey, name, RRF_RT_REG_DWORD, nullptr, &value, &size);
    return result == ERROR_SUCCESS;
}

void DisableDefender() {
    ClearLog();
    AppendLog(T().disablingDefender);

    const wchar_t* defenderPolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender";
    const wchar_t* realtimePolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Real-Time Protection";

    SetDword(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiSpyware", 1);
    SetDword(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiVirus", 1);
    SetDword(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableRealtimeMonitoring", 1);
    SetDword(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableBehaviorMonitoring", 1);
    SetDword(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableOnAccessProtection", 1);
    SetDword(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableScanOnRealtimeEnable", 1);

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    StopServiceByName(scm, kDefenderService);
    SetServiceStartup(scm, kDefenderService, SERVICE_DISABLED);
    CloseServiceHandle(scm);

    SetWindowTextW(gDefenderBadge, T().defenderPartlyDisabled);
    AppendLog(T().doneDefenderDisable);
    AppendLog(T().restart);
}

void EnableDefender() {
    ClearLog();
    AppendLog(T().enablingDefender);

    const wchar_t* defenderPolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender";
    const wchar_t* realtimePolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Real-Time Protection";

    DeleteValueIfExists(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiSpyware");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiVirus");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableRealtimeMonitoring");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableBehaviorMonitoring");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableOnAccessProtection");
    DeleteValueIfExists(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableScanOnRealtimeEnable");
    AppendLog(T().defenderPolicyRemoved);

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    SetServiceStartup(scm, kDefenderService, SERVICE_AUTO_START);
    StartServiceByName(scm, kDefenderService);
    CloseServiceHandle(scm);

    SetWindowTextW(gDefenderBadge, T().defenderEnabled);
    AppendLog(T().doneDefenderEnable);
    AppendLog(T().restart);
}

void CleanJunkFiles() {
    ClearLog();
    AppendLog(T().cleaningJunk);

    ULONGLONG bytesDeleted = 0;
    int filesDeleted = 0;
    int skipped = 0;

    wchar_t tempPath[MAX_PATH] = {};
    if (GetTempPathW(MAX_PATH, tempPath) > 0) {
        CleanDirectoryContents(L"User temp", tempPath, bytesDeleted, filesDeleted, skipped);
    }

    wchar_t windowsDir[MAX_PATH] = {};
    if (GetWindowsDirectoryW(windowsDir, MAX_PATH) > 0) {
        CleanDirectoryContents(L"Windows temp", std::wstring(windowsDir) + L"\\Temp", bytesDeleted, filesDeleted, skipped);
        CleanDirectoryContents(L"Windows Update cache", std::wstring(windowsDir) + L"\\SoftwareDistribution\\Download", bytesDeleted, filesDeleted, skipped);
    }

    std::wstring internetCache = GetKnownFolderPath(CSIDL_INTERNET_CACHE);
    if (!internetCache.empty()) {
        CleanDirectoryContents(L"Internet cache", internetCache, bytesDeleted, filesDeleted, skipped);
    }

    HRESULT recycleResult = SHEmptyRecycleBinW(gMain, nullptr, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND);
    if (SUCCEEDED(recycleResult)) {
        AppendLog(L"Recycle Bin: emptied");
    }
    else {
        std::wstringstream ss;
        ss << L"Recycle Bin: skipped - HRESULT 0x" << std::hex << recycleResult;
        AppendLog(ss.str());
        skipped++;
    }

    std::wstringstream summary;
    summary << T().doneCleanup << L" Files: " << filesDeleted
        << L", Freed: " << FormatBytes(bytesDeleted)
        << L", Skipped: " << skipped;
    AppendLog(L"");
    AppendLog(summary.str());

    std::wstringstream badge;
    badge << T().doneCleanup << L" Freed: " << FormatBytes(bytesDeleted);
    SetWindowTextW(gCleanupBadge, badge.str().c_str());
}

std::wstring StartupTypeText(DWORD type) {
    switch (type) {
    case SERVICE_AUTO_START:
        return L"Automatic";
    case SERVICE_DEMAND_START:
        return L"Manual";
    case SERVICE_DISABLED:
        return L"Disabled";
    default:
        return L"Other";
    }
}

std::wstring ServiceStateText(DWORD state) {
    switch (state) {
    case SERVICE_STOPPED:
        return L"Stopped";
    case SERVICE_RUNNING:
        return L"Running";
    case SERVICE_START_PENDING:
        return L"Start pending";
    case SERVICE_STOP_PENDING:
        return L"Stop pending";
    default:
        return L"Other";
    }
}

void ShowStatus() {
    ClearLog();
    AppendLog(T().checking);

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    int existingServices = 0;
    int disabledServices = 0;
    int stoppedServices = 0;

    for (const auto name : kServices) {
        SC_HANDLE service = nullptr;
        if (!OpenServiceHandle(scm, name, SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG, service)) {
            continue;
        }

        SERVICE_STATUS_PROCESS status = {};
        DWORD needed = 0;
        QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>(&status), sizeof(status), &needed);

        DWORD bytesNeeded = 0;
        QueryServiceConfigW(service, nullptr, 0, &bytesNeeded);
        std::vector<BYTE> buffer(bytesNeeded);
        auto config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
        const bool gotConfig = QueryServiceConfigW(service, config, bytesNeeded, &bytesNeeded) == TRUE;

        existingServices++;
        if (status.dwCurrentState == SERVICE_STOPPED) {
            stoppedServices++;
        }
        if (gotConfig && config->dwStartType == SERVICE_DISABLED) {
            disabledServices++;
        }

        std::wstringstream ss;
        ss << name << L": " << ServiceStateText(status.dwCurrentState);
        if (gotConfig) {
            ss << L", Startup: " << StartupTypeText(config->dwStartType);
        }
        AppendLog(ss.str());

        CloseServiceHandle(service);
    }

    CloseServiceHandle(scm);

    DWORD noAutoUpdate = 0;
    DWORD size = sizeof(noAutoUpdate);
    LONG result = RegGetValueW(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU",
        L"NoAutoUpdate",
        RRF_RT_REG_DWORD,
        nullptr,
        &noAutoUpdate,
        &size);

    const bool policyDisabled = result == ERROR_SUCCESS && noAutoUpdate == 1;
    const bool allExistingServicesDisabled = existingServices > 0 && disabledServices == existingServices;
    const bool allExistingServicesStopped = existingServices > 0 && stoppedServices == existingServices;

    std::wstring assessment;
    if (policyDisabled && allExistingServicesDisabled && allExistingServicesStopped) {
        assessment = T().updateDisabled;
    }
    else if (policyDisabled || disabledServices > 0 || stoppedServices > 0) {
        assessment = T().updatePartlyDisabled;
    }
    else {
        assessment = T().updateEnabled;
    }

    SetWindowTextW(gBadge, assessment.c_str());

    std::wstringstream verdict;
    verdict << T().currentStatePrefix << L": " << assessment;
    AppendLog(L"");
    AppendLog(verdict.str());

    std::wstringstream policy;
    policy << L"NoAutoUpdate: ";
    if (result == ERROR_SUCCESS) {
        policy << noAutoUpdate;
    }
    else {
        policy << L"(not set)";
    }
    AppendLog(policy.str());
}

void ShowDefenderStatus() {
    ClearLog();
    AppendLog(T().checkingDefender);

    const wchar_t* defenderPolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender";
    const wchar_t* realtimePolicy = L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Real-Time Protection";

    DWORD disableAntiSpyware = 0;
    DWORD disableAntiVirus = 0;
    DWORD disableRealtime = 0;
    const bool hasDisableAntiSpyware = ReadDwordValue(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiSpyware", disableAntiSpyware);
    const bool hasDisableAntiVirus = ReadDwordValue(HKEY_LOCAL_MACHINE, defenderPolicy, L"DisableAntiVirus", disableAntiVirus);
    const bool hasDisableRealtime = ReadDwordValue(HKEY_LOCAL_MACHINE, realtimePolicy, L"DisableRealtimeMonitoring", disableRealtime);
    const bool policyDisabled =
        (hasDisableAntiSpyware && disableAntiSpyware == 1) ||
        (hasDisableAntiVirus && disableAntiVirus == 1) ||
        (hasDisableRealtime && disableRealtime == 1);

    bool serviceExists = false;
    bool serviceStopped = false;
    bool serviceDisabled = false;

    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        AppendLog(T().openScmFailed);
        return;
    }

    SC_HANDLE service = OpenServiceW(scm, kDefenderService, SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    if (service) {
        serviceExists = true;

        SERVICE_STATUS_PROCESS status = {};
        DWORD needed = 0;
        if (QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>(&status), sizeof(status), &needed)) {
            serviceStopped = status.dwCurrentState == SERVICE_STOPPED;
        }

        DWORD bytesNeeded = 0;
        QueryServiceConfigW(service, nullptr, 0, &bytesNeeded);
        std::vector<BYTE> buffer(bytesNeeded);
        auto config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
        const bool gotConfig = QueryServiceConfigW(service, config, bytesNeeded, &bytesNeeded) == TRUE;
        if (gotConfig) {
            serviceDisabled = config->dwStartType == SERVICE_DISABLED;
        }

        std::wstringstream ss;
        ss << kDefenderService << L": " << ServiceStateText(status.dwCurrentState);
        if (gotConfig) {
            ss << L", Startup: " << StartupTypeText(config->dwStartType);
        }
        AppendLog(ss.str());
        CloseServiceHandle(service);
    }
    else {
        const DWORD error = GetLastError();
        std::wstringstream ss;
        ss << kDefenderService << L": ";
        if (error == ERROR_SERVICE_DOES_NOT_EXIST) {
            ss << T().missingService;
        }
        else {
            ss << LastErrorText(error);
        }
        AppendLog(ss.str());
    }

    CloseServiceHandle(scm);

    std::wstring assessment;
    if (!serviceExists) {
        assessment = T().defenderUnavailable;
    }
    else if (policyDisabled && serviceStopped && serviceDisabled) {
        assessment = T().defenderDisabled;
    }
    else if (policyDisabled || serviceStopped || serviceDisabled) {
        assessment = T().defenderPartlyDisabled;
    }
    else {
        assessment = T().defenderEnabled;
    }

    SetWindowTextW(gDefenderBadge, assessment.c_str());

    std::wstringstream verdict;
    verdict << T().currentStatePrefix << L": " << assessment;
    AppendLog(L"");
    AppendLog(verdict.str());

    std::wstringstream policy;
    policy << L"DisableAntiSpyware: ";
    policy << (hasDisableAntiSpyware ? std::to_wstring(disableAntiSpyware) : L"(not set)");
    AppendLog(policy.str());

    std::wstringstream realtime;
    realtime << L"DisableRealtimeMonitoring: ";
    realtime << (hasDisableRealtime ? std::to_wstring(disableRealtime) : L"(not set)");
    AppendLog(realtime.str());
}

void ApplyLanguage() {
    SetWindowTextW(gMain, T().windowTitle);
    SetWindowTextW(gTitle, T().title);
    SetWindowTextW(gHint, T().hint);
    SetWindowTextW(gLanguageLabel, T().language);
    SetWindowTextW(gBadge, T().ready);
    SetWindowTextW(gDefenderBadge, T().ready);
    SetWindowTextW(gCleanupBadge, T().cleanupReady);
    SetWindowTextW(gDisable, T().disable);
    SetWindowTextW(gEnable, T().enable);
    SetWindowTextW(gStatus, T().status);
    SetWindowTextW(gDefenderDisable, T().defenderDisable);
    SetWindowTextW(gDefenderEnable, T().defenderEnable);
    SetWindowTextW(gDefenderStatus, T().defenderStatus);
    SetWindowTextW(gCleanup, T().cleanup);
    ClearLog();
    AppendLog(T().ready);
    InvalidateRect(gMain, nullptr, TRUE);
    UpdateWindow(gMain);
}

void FillRoundedRect(HDC dc, const RECT& rect, int radius, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void StrokeRoundedRect(HDC dc, const RECT& rect, int radius, COLORREF color) {
    HBRUSH oldBrush = reinterpret_cast<HBRUSH>(SelectObject(dc, GetStockObject(NULL_BRUSH)));
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void PaintBackground(HWND hwnd, HDC dc) {
    RECT client = {};
    GetClientRect(hwnd, &client);

    HBRUSH bg = CreateSolidBrush(Rgb(244, 247, 249));
    FillRect(dc, &client, bg);
    DeleteObject(bg);

    RECT hero = { 0, 0, client.right, 148 };
    HBRUSH heroBrush = CreateSolidBrush(Rgb(24, 32, 45));
    FillRect(dc, &hero, heroBrush);
    DeleteObject(heroBrush);

    RECT accent = { 0, 146, client.right, 150 };
    HBRUSH accentBrush = CreateSolidBrush(Rgb(28, 183, 161));
    FillRect(dc, &accent, accentBrush);
    DeleteObject(accentBrush);

    RECT languagePanel = { 500, 28, 682, 84 };
    FillRoundedRect(dc, languagePanel, 18, Rgb(35, 46, 64));
    StrokeRoundedRect(dc, languagePanel, 18, Rgb(61, 75, 96));

    RECT actionPanel = { 28, 176, 682, 288 };
    FillRoundedRect(dc, actionPanel, 18, Rgb(255, 255, 255));
    StrokeRoundedRect(dc, actionPanel, 18, Rgb(221, 228, 236));

    RECT defenderPanel = { 28, 306, 682, 418 };
    FillRoundedRect(dc, defenderPanel, 18, Rgb(255, 255, 255));
    StrokeRoundedRect(dc, defenderPanel, 18, Rgb(221, 228, 236));

    RECT cleanupPanel = { 28, 436, 682, 548 };
    FillRoundedRect(dc, cleanupPanel, 18, Rgb(255, 255, 255));
    StrokeRoundedRect(dc, cleanupPanel, 18, Rgb(221, 228, 236));

    RECT logPanel = { 28, 574, 682, 808 };
    FillRoundedRect(dc, logPanel, 18, Rgb(255, 255, 255));
    StrokeRoundedRect(dc, logPanel, 18, Rgb(221, 228, 236));
}

COLORREF ButtonColor(UINT id) {
    switch (id) {
    case IDC_DISABLE:
    case IDC_DEFENDER_DISABLE:
        return Rgb(210, 71, 82);
    case IDC_ENABLE:
    case IDC_DEFENDER_ENABLE:
        return Rgb(28, 142, 104);
    case IDC_STATUS:
    case IDC_DEFENDER_STATUS:
        return Rgb(48, 96, 166);
    case IDC_CLEANUP:
        return Rgb(184, 119, 36);
    default:
        return Rgb(48, 96, 166);
    }
}

void DrawModernButton(const DRAWITEMSTRUCT* item) {
    HDC dc = item->hDC;
    RECT rect = item->rcItem;
    const bool pressed = (item->itemState & ODS_SELECTED) != 0;
    const bool focused = (item->itemState & ODS_FOCUS) != 0;

    OffsetRect(&rect, 0, pressed ? 1 : 0);

    COLORREF color = ButtonColor(item->CtlID);
    if (pressed) {
        color = Rgb(GetRValue(color) * 8 / 10, GetGValue(color) * 8 / 10, GetBValue(color) * 8 / 10);
    }

    FillRoundedRect(dc, rect, 14, color);

    if (focused) {
        RECT focusRect = rect;
        InflateRect(&focusRect, -4, -4);
        StrokeRoundedRect(dc, focusRect, 10, Rgb(255, 255, 255));
    }

    wchar_t text[128] = {};
    GetWindowTextW(item->hwndItem, text, 128);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, Rgb(255, 255, 255));
    HGDIOBJ oldFont = SelectObject(dc, gButtonFont);
    DrawTextW(dc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldFont);
}

void CreateUi(HWND hwnd) {
    gWindowBrush = CreateSolidBrush(Rgb(244, 247, 249));
    gEditBrush = CreateSolidBrush(Rgb(250, 252, 253));
    gHeroBrush = CreateSolidBrush(Rgb(24, 32, 45));
    gCardBrush = CreateSolidBrush(Rgb(255, 255, 255));

    gTitleFont = CreateFontW(30, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    gFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    gSmallFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    gButtonFont = CreateFontW(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    gLogFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Consolas");

    gTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 36, 28, 430, 38, hwnd,
        ControlId(IDC_TITLE), nullptr, nullptr);
    gHint = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 38, 72, 452, 24, hwnd,
        ControlId(IDC_HINT), nullptr, nullptr);
    gLanguageLabel = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 520, 38, 58, 22, hwnd,
        ControlId(IDC_LANGUAGE_LABEL), nullptr, nullptr);
    gLanguage = CreateWindowW(WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        580, 34, 86, 140, hwnd, ControlId(IDC_LANGUAGE), nullptr, nullptr);

    SendMessageW(gLanguage, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"中文"));
    SendMessageW(gLanguage, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"English"));
    SendMessageW(gLanguage, CB_SETCURSEL, 0, 0);

    gBadge = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER, 54, 204, 604, 28, hwnd,
        ControlId(IDC_BADGE), nullptr, nullptr);
    gDisable = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        54, 240, 182, 42, hwnd, ControlId(IDC_DISABLE), nullptr, nullptr);
    gEnable = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        264, 240, 182, 42, hwnd, ControlId(IDC_ENABLE), nullptr, nullptr);
    gStatus = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        474, 240, 182, 42, hwnd, ControlId(IDC_STATUS), nullptr, nullptr);
    gDefenderBadge = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER, 54, 334, 604, 28, hwnd,
        ControlId(IDC_DEFENDER_BADGE), nullptr, nullptr);
    gDefenderDisable = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        54, 370, 182, 42, hwnd, ControlId(IDC_DEFENDER_DISABLE), nullptr, nullptr);
    gDefenderEnable = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        264, 370, 182, 42, hwnd, ControlId(IDC_DEFENDER_ENABLE), nullptr, nullptr);
    gDefenderStatus = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        474, 370, 182, 42, hwnd, ControlId(IDC_DEFENDER_STATUS), nullptr, nullptr);
    gCleanupBadge = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER, 54, 456, 604, 28, hwnd,
        ControlId(IDC_CLEANUP_BADGE), nullptr, nullptr);
    gCleanup = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW,
        264, 492, 182, 42, hwnd, ControlId(IDC_CLEANUP), nullptr, nullptr);
    gLog = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL |
        ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        48, 594, 612, 196, hwnd, ControlId(IDC_LOG), nullptr, nullptr);

    SendMessageW(gTitle, WM_SETFONT, reinterpret_cast<WPARAM>(gTitleFont), TRUE);
    SendMessageW(gHint, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    SendMessageW(gLanguageLabel, WM_SETFONT, reinterpret_cast<WPARAM>(gSmallFont), TRUE);
    SendMessageW(gLanguage, WM_SETFONT, reinterpret_cast<WPARAM>(gSmallFont), TRUE);
    SendMessageW(gBadge, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gDefenderBadge, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gCleanupBadge, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gDisable, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gEnable, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gStatus, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gDefenderDisable, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gDefenderEnable, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gDefenderStatus, WM_SETFONT, reinterpret_cast<WPARAM>(gButtonFont), TRUE);
    SendMessageW(gCleanup, WM_SETFONT, reinterpret_cast<WPARAM>(gSmallFont), TRUE);
    SendMessageW(gLog, WM_SETFONT, reinterpret_cast<WPARAM>(gLogFont), TRUE);
    SendMessageW(gLog, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(14, 14));

    ApplyLanguage();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        gMain = hwnd;
        CreateUi(hwnd);
        if (!IsAdministrator()) {
            MessageBoxW(hwnd, T().notAdmin, T().windowTitle, MB_ICONWARNING);
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_LANGUAGE:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                gChinese = SendMessageW(gLanguage, CB_GETCURSEL, 0, 0) == 0;
                ApplyLanguage();
            }
            break;
        case IDC_DISABLE:
            DisableUpdates();
            break;
        case IDC_ENABLE:
            EnableUpdates();
            break;
        case IDC_STATUS:
            ShowStatus();
            break;
        case IDC_DEFENDER_DISABLE:
            DisableDefender();
            break;
        case IDC_DEFENDER_ENABLE:
            EnableDefender();
            break;
        case IDC_DEFENDER_STATUS:
            ShowDefenderStatus();
            break;
        case IDC_CLEANUP:
            CleanJunkFiles();
            break;
        default:
            break;
        }
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps = {};
        HDC dc = BeginPaint(hwnd, &ps);
        PaintBackground(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        HWND control = reinterpret_cast<HWND>(lParam);
        const int id = GetDlgCtrlID(control);

        if (id == IDC_TITLE) {
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, Rgb(24, 32, 45));
            SetTextColor(dc, Rgb(255, 255, 255));
            return reinterpret_cast<LRESULT>(gHeroBrush);
        }
        if (id == IDC_HINT || id == IDC_LANGUAGE_LABEL) {
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, Rgb(24, 32, 45));
            SetTextColor(dc, Rgb(204, 215, 229));
            return reinterpret_cast<LRESULT>(gHeroBrush);
        }
        if (id == IDC_BADGE || id == IDC_DEFENDER_BADGE || id == IDC_CLEANUP_BADGE) {
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, Rgb(255, 255, 255));
            SetTextColor(dc, Rgb(24, 32, 45));
            return reinterpret_cast<LRESULT>(gCardBrush);
        }

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, Rgb(45, 55, 72));
        return reinterpret_cast<LRESULT>(gWindowBrush);
    }

    case WM_CTLCOLOREDIT:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, Rgb(42, 52, 68));
        SetBkColor(dc, Rgb(250, 252, 253));
        return reinterpret_cast<LRESULT>(gEditBrush);
    }

    case WM_DRAWITEM:
        DrawModernButton(reinterpret_cast<DRAWITEMSTRUCT*>(lParam));
        return TRUE;

    case WM_DESTROY:
        if (gFont) {
            DeleteObject(gFont);
        }
        if (gTitleFont) {
            DeleteObject(gTitleFont);
        }
        if (gSmallFont) {
            DeleteObject(gSmallFont);
        }
        if (gButtonFont) {
            DeleteObject(gButtonFont);
        }
        if (gLogFont) {
            DeleteObject(gLogFont);
        }
        if (gWindowBrush) {
            DeleteObject(gWindowBrush);
        }
        if (gEditBrush) {
            DeleteObject(gEditBrush);
        }
        if (gHeroBrush) {
            DeleteObject(gHeroBrush);
        }
        if (gCardBrush) {
            DeleteObject(gCardBrush);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    const wchar_t className[] = L"WindowsUpdateToolGuiWindow";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = className;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, className, zh.windowTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 728, 862,
        nullptr, nullptr, instance, nullptr);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

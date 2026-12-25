// WH3069 V1.1 Windows installer (self-contained, VST3 embedded as resource).
// Installs to C:\Program Files\Common Files\VST3\WH3069.vst3\
// Writes uninstall entry + uninstaller copy. /uninstall removes it.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <string>

static const wchar_t* kApp = L"WH3069";
static const wchar_t* kVer = L"1.1";
static const wchar_t* kPub = L"White House Audio";

static std::wstring vst3Dir() {
    wchar_t buf[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILES_COMMON, nullptr, 0, buf)))
        return std::wstring(buf) + L"\\VST3\\WH3069.vst3";
    return L"C:\\Program Files\\Common Files\\VST3\\WH3069.vst3";
}
static bool mkdirs(const std::wstring& p) {
    std::wstring cur;
    for (size_t i = 0; i < p.size(); ++i) {
        cur += p[i];
        if (p[i] == L'\\' && cur.size() > 3) CreateDirectoryW(cur.c_str(), nullptr);
    }
    CreateDirectoryW(p.c_str(), nullptr);
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
static bool writeFile(const std::wstring& path, const void* data, DWORD size) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, data, size, &written, nullptr);
    CloseHandle(h);
    return ok && written == size;
}
static void regStr(HKEY k, const wchar_t* name, const std::wstring& v) {
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
}

static int doUninstall() {
    if (MessageBoxW(nullptr, L"Remove WH3069 V1.1?", L"WH3069 Uninstall", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    std::wstring dir = vst3Dir();
    DeleteFileW((dir + L"\\Contents\\x86_64-win\\WH3069.vst3").c_str());
    RemoveDirectoryW((dir + L"\\Contents\\x86_64-win").c_str());
    RemoveDirectoryW((dir + L"\\Contents").c_str());
    RemoveDirectoryW(dir.c_str());
    RegDeleteKeyW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WH3069");
    wchar_t self[MAX_PATH]; GetModuleFileNameW(nullptr, self, MAX_PATH);
    // schedule self-delete of uninstaller copy
    std::wstring cmd = L"cmd /c ping 127.0.0.1 -n 2 >nul & del \"" + std::wstring(self) + L"\"";
    STARTUPINFOW si{sizeof(si)}; PROCESS_INFORMATION pi{};
    CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    MessageBoxW(nullptr, L"WH3069 removed.", L"WH3069", MB_OK | MB_ICONINFORMATION);
    return 0;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR cmdline, int) {
    if (cmdline && wcsstr(cmdline, L"/uninstall")) return doUninstall();
    std::wstring dir = vst3Dir();
    std::wstring msg = L"Install WH3069 V1.1 (VST3, 64-bit) by White House Audio?\n\nDestination:\n" + dir +
        L"\n\nClose your DAW before installing. After install, rescan plug-ins in your DAW.";
    if (MessageBoxW(nullptr, msg.c_str(), L"WH3069 V1.1 Setup", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK)
        return 0;
    HRSRC res = FindResourceW(inst, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!res) { MessageBoxW(nullptr, L"Embedded plug-in missing.", L"WH3069 Setup", MB_OK | MB_ICONERROR); return 1; }
    HGLOBAL g = LoadResource(inst, res);
    const void* data = LockResource(g);
    DWORD size = SizeofResource(inst, res);
    std::wstring binDir = dir + L"\\Contents\\x86_64-win";
    if (!mkdirs(binDir) || !writeFile(binDir + L"\\WH3069.vst3", data, size)) {
        MessageBoxW(nullptr, L"Install failed. Run as administrator and close your DAW, then retry.",
                    L"WH3069 Setup", MB_OK | MB_ICONERROR);
        return 1;
    }
    // uninstaller copy + registry entry
    wchar_t self[MAX_PATH]; GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring uninst = dir + L"\\uninstall.exe";
    CopyFileW(self, uninst.c_str(), FALSE);
    HKEY k;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WH3069",
            0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        regStr(k, L"DisplayName", L"WH3069 V1.1");
        regStr(k, L"DisplayVersion", kVer);
        regStr(k, L"Publisher", kPub);
        regStr(k, L"InstallLocation", dir);
        regStr(k, L"UninstallString", L"\"" + uninst + L"\" /uninstall");
        DWORD one = 1;
        RegSetValueExW(k, L"NoModify", 0, REG_DWORD, (const BYTE*)&one, sizeof(one));
        RegSetValueExW(k, L"NoRepair", 0, REG_DWORD, (const BYTE*)&one, sizeof(one));
        RegCloseKey(k);
    }
    MessageBoxW(nullptr, L"WH3069 V1.1 installed.\n\nOpen your DAW and rescan VST3 plug-ins.",
                L"WH3069 Setup", MB_OK | MB_ICONINFORMATION);
    return 0;
}

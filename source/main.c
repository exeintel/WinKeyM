#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APP_NAME "WinKeyM"
#define APP_VER "1.0"
#define APP_DEV "ExEintel"
#define REG_SPP L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\SoftwareProtectionPlatform"
#define REG_WIN L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"

void setCol(int c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

int isElevated() {
    HANDLE hT; TOKEN_ELEVATION te; DWORD sz = sizeof(te);
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hT)) return 0;
    int r = GetTokenInformation(hT, TokenElevation, &te, sz, &sz) && te.TokenIsElevated;
    CloseHandle(hT);
    return r;
}

void elevateRestart() {
    wchar_t path[MAX_PATH], args[32768] = L"";
    int ac; LPWSTR *av = CommandLineToArgvW(GetCommandLineW(), &ac);
    for (int i = 1; i < ac; i++) {
        if (i > 1) wcscat(args, L" ");
        BOOL q = wcschr(av[i], L' ') != NULL;
        if (q) wcscat(args, L"\""); wcscat(args, av[i]); if (q) wcscat(args, L"\"");
    }
    LocalFree(av);
    GetModuleFileNameW(NULL, path, MAX_PATH);
    ShellExecuteW(NULL, L"runas", path, args, NULL, SW_SHOW);
    exit(0);
}

int exec(const char *cmd, char *out, int max) {
    FILE *p = _popen(cmd, "r");
    if (!p) return -1;
    if (out) {
        int i = 0;
        while (i < max - 1 && fgets(out + i, max - i, p))
            i += (int)strlen(out + i);
        out[i] = 0;
    }
    return _pclose(p);
}

int readRegDword(const wchar_t *subkey, const wchar_t *value) {
    HKEY hk; DWORD data = 0, sz = sizeof(data);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, subkey, 0, KEY_READ | KEY_WOW64_64KEY, &hk) == ERROR_SUCCESS) {
        RegQueryValueExW(hk, value, NULL, NULL, (LPBYTE)&data, &sz);
        RegCloseKey(hk);
    }
    return (int)data;
}

int readRegStr(const wchar_t *subkey, const wchar_t *value, wchar_t *buf, DWORD max) {
    HKEY hk; DWORD sz = max;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, subkey, 0, KEY_READ | KEY_WOW64_64KEY, &hk) != ERROR_SUCCESS)
        return -1;
    int r = RegQueryValueExW(hk, value, NULL, NULL, (LPBYTE)buf, &sz);
    RegCloseKey(hk);
    return r == ERROR_SUCCESS ? 0 : -1;
}

int getActivationStatus() {
    return readRegDword(REG_SPP, L"ActivationStatus");
}

void cmdInfo() {
    setCol(11); printf("=== %s ===\n", APP_NAME);
    setCol(7);  printf("Version   : %s\n", APP_VER);
    printf("Developer : %s\n", APP_DEV);
    printf("Desc      : Windows Activation Manager\n\n");
    printf("Commands:\n");
    printf("  %-20s Show program information\n", "-i");
    printf("  %-20s Check activation status\n", "-a -i");
    printf("  %-20s Activate Windows (prompts for key)\n", "-a");
    printf("  %-20s Activate Windows with product key\n", "-a <key>");
    printf("  %-20s Deactivate Windows (remove key)\n", "-a kill");
    printf("  %-20s Show activation type\n", "-i -type");
    printf("  %-20s Show product key\n", "-i key");
    setCol(7);
}

void cmdCheckActivation() {
    if (getActivationStatus() == 1) {
        setCol(10); printf("Windows is activated\n");
    } else {
        setCol(12); printf("Windows is NOT activated\n");
    }
    setCol(7);
}

int promptConfirm(const char *msg) {
    printf("%s (y/N): ", msg);
    char buf[32];
    if (!fgets(buf, sizeof(buf), stdin)) return 0;
    return buf[0] == 'y' || buf[0] == 'Y';
}

void cmdActivate(const char *key) {
    char cmd[1024];
    if (!key) {
        printf("Enter Windows product key: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) return;
        size_t len = strlen(buf);
        while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) buf[--len] = 0;
        if (len == 0) { printf("No key entered.\n"); return; }
        key = buf;
    }

    snprintf(cmd, sizeof(cmd),
        "cscript //nologo \"%ls\\system32\\slmgr.vbs\" /ipk %s >nul 2>nul",
        _wgetenv(L"SYSTEMROOT") ? _wgetenv(L"SYSTEMROOT") : L"C:\\Windows", key);
    int r = system(cmd);
    if (r != 0) {
        setCol(12); printf("Failed to install product key (error: %d)\n", r);
        setCol(7); return;
    }
    printf("Product key installed. Attempting activation...\n");

    snprintf(cmd, sizeof(cmd),
        "cscript //nologo \"%ls\\system32\\slmgr.vbs\" /ato >nul 2>nul",
        _wgetenv(L"SYSTEMROOT") ? _wgetenv(L"SYSTEMROOT") : L"C:\\Windows");
    r = system(cmd);
    if (r == 0) {
        setCol(10); printf("Windows activated successfully!\n");
    } else {
        setCol(12); printf("Activation failed (error: %d). Try online activation.\n", r);
    }
    setCol(7);
}

void cmdDeactivate() {
    if (!promptConfirm("WARNING: This will remove your Windows activation. Continue?"))
        return;
    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
        "cscript //nologo \"%ls\\system32\\slmgr.vbs\" /upk >nul 2>nul",
        _wgetenv(L"SYSTEMROOT") ? _wgetenv(L"SYSTEMROOT") : L"C:\\Windows");
    system(cmd);

    snprintf(cmd, sizeof(cmd),
        "cscript //nologo \"%ls\\system32\\slmgr.vbs\" /cpky >nul 2>nul",
        _wgetenv(L"SYSTEMROOT") ? _wgetenv(L"SYSTEMROOT") : L"C:\\Windows");
    system(cmd);

    setCol(10); printf("Product key removed.\n");
    setCol(7);
}

void cmdActivationType() {
    int status = getActivationStatus();
    if (status == 0) {
        setCol(12); printf("Activation type: 0 - No activation\n");
        setCol(7); return;
    }

    wchar_t channel[128];
    int type = 1;

    if (readRegStr(REG_WIN, L"ProductKeyChannel", channel, sizeof(channel)/2) == 0) {
        if (wcsstr(channel, L"Retail") || wcsstr(channel, L"OEM"))
            type = 1;
    }

    char out[4096];
    exec("cscript //nologo \"%SYSTEMROOT%\\system32\\slmgr.vbs\" /dli 2>nul", out, sizeof(out));

    if (strstr(out, "Digital") || strstr(out, "digital")) {
        type = 2;
        if (strstr(out, "account") || strstr(out, "Account"))
            type = 3;
    }

    char out2[256];
    exec("cscript //nologo \"%SYSTEMROOT%\\system32\\slmgr.vbs\" /dli 2>nul", out2, sizeof(out2));

    const char *desc = "Unknown";
    switch (type) {
        case 1: desc = "Retail / Product key"; break;
        case 2: desc = "Digital license (hardware-bound)"; break;
        case 3: desc = "Digital license (Microsoft account)"; break;
    }
    setCol(10); printf("Activation type: %d - %s\n", type, desc);
    setCol(7);
}

void cmdProductKey() {
    if (getActivationStatus() != 1) {
        setCol(12); printf("invalid os activation\n");
        setCol(7); return;
    }

    wchar_t key[256] = L"";
    if (readRegStr(REG_SPP, L"ProductKey", key, sizeof(key)/2) == 0 && wcslen(key) > 0) {
        wprintf(L"Product Key: %ls\n", key);
        setCol(7); return;
    }

    char out[4096];
    exec("cscript //nologo \"%SYSTEMROOT%\\system32\\slmgr.vbs\" /dli 2>nul", out, sizeof(out));
    char *p = strstr(out, "Partial Product Key");
    if (p) {
        p = strchr(p, ':');
        if (p) {
            p++;
            while (*p == ' ') p++;
            printf("Product Key (partial): %5s\n", p);
            setCol(7); return;
        }
    }

    setCol(12); printf("Could not retrieve product key.\n");
    setCol(7);
}

int main() {
    if (!SetConsoleOutputCP(CP_ACP))
        SetConsoleOutputCP(1252);
    SetConsoleCP(1252);

    if (!isElevated()) {
        elevateRestart();
        return 0;
    }

    int argc;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argc < 2) {
        cmdInfo();
        LocalFree(argv);
        return 0;
    }

    char arg1[256], arg2[256];
    WideCharToMultiByte(CP_ACP, 0, argv[1], -1, arg1, sizeof(arg1), NULL, NULL);
    arg2[0] = 0;
    if (argc > 2)
        WideCharToMultiByte(CP_ACP, 0, argv[2], -1, arg2, sizeof(arg2), NULL, NULL);

    if (strcmp(arg1, "-i") == 0) {
        if (argc == 2) {
            cmdInfo();
        } else if (strcmp(arg2, "-type") == 0) {
            cmdActivationType();
        } else if (strcmp(arg2, "key") == 0) {
            cmdProductKey();
        } else {
            setCol(12); printf("Unknown option: %s\n", arg2); setCol(7);
        }
    } else if (strcmp(arg1, "-a") == 0) {
        if (argc == 2) {
            cmdActivate(NULL);
        } else if (strcmp(arg2, "-i") == 0) {
            cmdCheckActivation();
        } else if (strcmp(arg2, "kill") == 0) {
            cmdDeactivate();
        } else {
            cmdActivate(arg2);
        }
    } else {
        setCol(12); printf("Unknown command: %s\n", arg1);
        setCol(7); printf("Use WinKeyM.exe -i for help\n");
    }

    LocalFree(argv);
    return 0;
}

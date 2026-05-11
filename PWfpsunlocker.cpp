#include <iostream>
#include <Windows.h>
#include <TlHelp32.h>

DWORD GetProcId(const wchar_t* procName) {
    DWORD procId = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W procEntry;
        procEntry.dwSize = sizeof(procEntry);
        if (Process32FirstW(hSnap, &procEntry)) {
            do {
                if (!_wcsicmp(procEntry.szExeFile, procName)) {
                    procId = procEntry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(hSnap, &procEntry));
        }
    }
    CloseHandle(hSnap);
    return procId;
}

uintptr_t GetModuleBaseAddress(DWORD procId, const wchar_t* modName) {
    uintptr_t modBaseAddr = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, procId);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W modEntry;
        modEntry.dwSize = sizeof(modEntry);
        if (Module32FirstW(hSnap, &modEntry)) {
            do {
                if (!_wcsicmp(modEntry.szModule, modName)) {
                    modBaseAddr = (uintptr_t)modEntry.modBaseAddr;
                    break;
                }
            } while (Module32NextW(hSnap, &modEntry));
        }
    }
    CloseHandle(hSnap);
    return modBaseAddr;
}

int GetMonitorRefreshRate() {
    DEVMODE devMode;
    devMode.dmSize = sizeof(devMode);

    if (EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &devMode)) {
        return devMode.dmDisplayFrequency;
    }

   
    return 60;
}

int main() {
    SetConsoleTitle(L"Pixel Worlds FPS Unlocker");
    std::cout << "Waiting for PixelWorlds.exe\n";

   
    DWORD procId = 0;
    while (!procId) {
        procId = GetProcId(L"PixelWorlds.exe");
        Sleep(100);
    }
    std::cout << "Found PixelWorlds.exe! Process ID: " << procId << "\n";

    
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, procId);
    if (!hProcess) {
        std::cout << "Please run it as administrator\n";
        system("pause");
        return 0;
    }

   
    uintptr_t baseAddress = GetModuleBaseAddress(procId, L"UnityPlayer.dll");
    if (!baseAddress) {
        std::cout << "Couldnt find UnityPlayer.dll\n";
        CloseHandle(hProcess);
        system("pause");
        return 0;
    }

    
    uintptr_t fpsOffset = 0x2063070;
    uintptr_t fpsAddress = baseAddress + fpsOffset;

    
    int newFps = GetMonitorRefreshRate();
    std::cout << "Found screen refresh rate: " << newFps << " Hz\n";

    
    if (WriteProcessMemory(hProcess, (BYTE*)fpsAddress, &newFps, sizeof(newFps), nullptr)) {
        std::cout << "Found! FPS Limit " << newFps << " :)\n";
    }
    else {
        std::cout << "Error: Couldnt write to memory...\n";
    }

    
    CloseHandle(hProcess);
    std::cout << "Press a button to leave\n";
    system("pause >nul");
    return 0;
}
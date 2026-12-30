#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdint>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

#include "offsets.h"

HWND g_Cs2Window = NULL;

class Memory {
public:
    HANDLE hProcess;

    template <typename T>
    T Read(uintptr_t address) {
        T buffer{};
        ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(address), &buffer, sizeof(T), nullptr);
        return buffer;
    }
};

uintptr_t GetModuleBase(DWORD pid, const wchar_t* name) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W me;
        me.dwSize = sizeof(me);
        if (Module32FirstW(hSnap, &me)) {
            do {
                if (!_wcsicmp(me.szModule, name)) {
                    CloseHandle(hSnap);
                    return (uintptr_t)me.modBaseAddr;
                }
            } while (Module32NextW(hSnap, &me));
        }
        CloseHandle(hSnap);
    }
    return 0;
}

void BhopLoop(HANDLE hProcess, uintptr_t clientBase) {
    Memory mem;
    mem.hProcess = hProcess;

    while (true) {
        // Base 1ms loop sleep to prevent 100% CPU usage
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

        if (GetForegroundWindow() != g_Cs2Window) continue;

        // Check if physical Spacebar is held
        if (!(GetAsyncKeyState(VK_SPACE) & 0x8000)) continue;

        uintptr_t localPawn = mem.Read<uintptr_t>(clientBase + Offsets::dwLocalPlayerPawn);
        if (!localPawn) continue;

        uint32_t flags = mem.Read<uint32_t>(localPawn + Offsets::m_fFlags);

        // Bit 0 = FL_ONGROUND
        if (flags & 1) {
            // Instant execution (0ms humanized delay)
            keybd_event(0x50, 0, 0, 0); // 'P' Key Down

            // Minimal 1ms hold time to ensure engine registers the keypress
            std::this_thread::sleep_for(std::chrono::milliseconds(1));

            keybd_event(0x50, 0, KEYEVENTF_KEYUP, 0); // 'P' Key Up

            // 15ms cooldown to prevent spamming within the same server tick (Sub-tick bypass)
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
    }
}

int main() {
    timeBeginPeriod(1);

    g_Cs2Window = FindWindowA(NULL, "Counter-Strike 2");
    if (!g_Cs2Window) {
        timeEndPeriod(1);
        return 1;
    }

    DWORD pid = 0;
    GetWindowThreadProcessId(g_Cs2Window, &pid);
    HANDLE hProcess = OpenProcess(PROCESS_VM_READ, FALSE, pid);
    if (!hProcess) {
        timeEndPeriod(1);
        return 1;
    }

    uintptr_t clientBase = GetModuleBase(pid, L"client.dll");
    if (!clientBase) {
        CloseHandle(hProcess);
        timeEndPeriod(1);
        return 1;
    }

    std::thread bhopThread(BhopLoop, hProcess, clientBase);
    bhopThread.detach();

    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }

    CloseHandle(hProcess);
    timeEndPeriod(1);

    return 0;
}
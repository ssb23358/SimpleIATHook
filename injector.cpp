#include <windows.h>
#include <stdio.h>

int main(int argc, char* argv[]) {
    if (argc != 3) return 1;
    
    DWORD dwPid = atoi(argv[2]);
    if (!dwPid) return 1;
    
    int szLen = MultiByteToWideChar(CP_ACP, 0, argv[1], -1, NULL, 0);
    wchar_t* wszPath = (wchar_t*)malloc(szLen * sizeof(wchar_t));
    MultiByteToWideChar(CP_ACP, 0, argv[1], -1, wszPath, szLen);
    
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, dwPid);
    if (!hProc) {
        free(wszPath);
        return 1;
    }
    
    SIZE_T szBufLen = szLen * sizeof(wchar_t);
    LPVOID pAddr = VirtualAllocEx(hProc, NULL, szBufLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pAddr) {
        CloseHandle(hProc);
        free(wszPath);
        return 1;
    }
    
    if (!WriteProcessMemory(hProc, pAddr, wszPath, szBufLen, NULL)) {
        VirtualFreeEx(hProc, pAddr, 0, MEM_RELEASE);
        CloseHandle(hProc);
        free(wszPath);
        return 1;
    }
    
    HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
    LPVOID pLoadLib = (LPVOID)GetProcAddress(hKernel, "LoadLibraryW");
    
    HANDLE hThread = CreateRemoteThread(hProc, NULL, 0, (LPTHREAD_START_ROUTINE)pLoadLib, pAddr, 0, NULL);
    if (!hThread) {
        VirtualFreeEx(hProc, pAddr, 0, MEM_RELEASE);
        CloseHandle(hProc);
        free(wszPath);
        return 1;
    }
    
    WaitForSingleObject(hThread, INFINITE);
    CloseHandle(hThread);
    VirtualFreeEx(hProc, pAddr, 0, MEM_RELEASE);
    CloseHandle(hProc);
    free(wszPath);
    
    return 0;
}
#include <winsock2.h>
#include <windows.h>

typedef int (WINAPI *pfnWSARecv)(SOCKET, LPWSABUF, DWORD, LPDWORD, LPDWORD, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
pfnWSARecv pOrigWSARecv = NULL;

int WINAPI HkWSARecv(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesRecvd, 
                     LPDWORD lpFlags, LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine) {
    MessageBoxW(NULL, L"Hooked!", L"WSARecv", MB_OK | MB_TOPMOST);
    return pOrigWSARecv(s, lpBuffers, dwBufferCount, lpNumberOfBytesRecvd, lpFlags, lpOverlapped, lpCompletionRoutine);
}

BOOL PatchImportTable(HMODULE hMod, LPCSTR szLib, LPCSTR szFunc, LPVOID pNew, LPVOID* ppOrig) {
    if (!hMod) hMod = GetModuleHandleW(NULL);
    
    PIMAGE_DOS_HEADER pDos = (PIMAGE_DOS_HEADER)hMod;
    if (pDos->e_magic != IMAGE_DOS_SIGNATURE) return FALSE;
    
    PIMAGE_NT_HEADERS pNt = (PIMAGE_NT_HEADERS)((BYTE*)hMod + pDos->e_lfanew);
    if (pNt->Signature != IMAGE_NT_SIGNATURE) return FALSE;
    
    PIMAGE_IMPORT_DESCRIPTOR pImport = (PIMAGE_IMPORT_DESCRIPTOR)((BYTE*)hMod + 
        pNt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    
    for (; pImport->Name; pImport++) {
        LPCSTR szDll = (LPCSTR)((BYTE*)hMod + pImport->Name);
        if (_stricmp(szDll, szLib) != 0) continue;
        
        PIMAGE_THUNK_DATA pThunk = (PIMAGE_THUNK_DATA)((BYTE*)hMod + pImport->FirstThunk);
        PIMAGE_THUNK_DATA pOrig = (PIMAGE_THUNK_DATA)((BYTE*)hMod + pImport->OriginalFirstThunk);
        
        for (; pThunk->u1.Function; pThunk++, pOrig++) {
            if (pOrig->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
            
            PIMAGE_IMPORT_BY_NAME pImportName = (PIMAGE_IMPORT_BY_NAME)((BYTE*)hMod + pOrig->u1.AddressOfData);
            if (strcmp((char*)pImportName->Name, szFunc) != 0) continue;
            
            DWORD dwOld;
            if (!VirtualProtect(&pThunk->u1.Function, sizeof(LPVOID), PAGE_READWRITE, &dwOld)) return FALSE;
            
            if (ppOrig) *ppOrig = (LPVOID)pThunk->u1.Function;
            pThunk->u1.Function = (DWORD_PTR)pNew;
            VirtualProtect(&pThunk->u1.Function, sizeof(LPVOID), dwOld, &dwOld);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL WINAPI DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {
    if (dwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        LoadLibraryW(L"ws2_32.dll");
        PatchImportTable(NULL, "ws2_32.dll", "WSARecv", (LPVOID)HkWSARecv, (LPVOID*)&pOrigWSARecv);
    }
    return TRUE;
}
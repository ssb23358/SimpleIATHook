#include <windows.h>

int main() {
    while (1) {
        MessageBoxW(NULL, L"Test Message", L"Test", MB_OK);
        Sleep(1000);
    }
    return 0;
}
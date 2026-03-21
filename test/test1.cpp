#include <windows.h>
#include <stdio.h>

int main() {
    printf("press keys (ESC to exit)\n");
    
    while (1) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            break;
        }
        
        for (int i = 0x41; i <= 0x5A; i++) {
            if (GetAsyncKeyState(i) & 0x8000) {
                printf("%c pressed\n", i);
                Sleep(200);
            }
        }
        
        Sleep(10);
    }
    
    return 0;
}
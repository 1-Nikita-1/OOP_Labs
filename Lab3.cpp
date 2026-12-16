#include <windows.h>
#include "Editor.h"

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    MyEditor editor;
    return editor.Run(hInstance, nCmdShow);
}
#include <windows.h>
#include <new>

#include "Editor.h"


int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    // Динамічне створення редактора
    MyEditor* editor = new (std::nothrow) MyEditor();

    if (!editor)
    {
        MessageBoxW(
            nullptr,
            L"Не вдалося створити редактор.",
            L"Помилка",
            MB_OK | MB_ICONERROR
        );

        return 1;
    }

    // Запуск програми
    int result = editor->Run(hInstance, nCmdShow);

    // Знищення динамічного об'єкта
    delete editor;

    return result;
}
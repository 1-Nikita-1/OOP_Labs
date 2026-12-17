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

    // Отримання єдиного екземпляра класу MyEditor.
    MyEditor* editor = MyEditor::GetInstance();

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

    int result = editor->Run(hInstance, nCmdShow);

    // Знищення Singleton після завершення роботи програми.
    MyEditor::DestroyInstance();

    return result;
}

#include <windows.h>

#include "module1.h"
#include "module2.h"


// Ідентифікатори пунктів меню
#define ID_WORK1 1001
#define ID_WORK2 1002

// Ідентифікатори поля результатів
#define ID_RESULT 3001


// Callback-функція головного вікна
LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg)
    {
        // Створення головного вікна
        case WM_CREATE:
        {
            // Поле для відображення результатів
            CreateWindowExW(
                0,
                L"STATIC",
                L"",
                WS_CHILD |
                WS_VISIBLE |
                SS_LEFT,
                20,
                30,
                740,
                100,
                hwnd,
                reinterpret_cast<HMENU>(ID_RESULT),
                GetModuleHandleW(nullptr),
                nullptr
            );

            break;
        }


        // Обробка команд меню
        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                // =========================
                // РОБОТА 1
                // Варіант 0
                // =========================
                case ID_WORK1:
                {
                    HWND hResult = GetDlgItem(
                        hwnd,
                        ID_RESULT
                    );

                    ShowTextDialog(
                        hwnd,
                        hResult
                    );

                    break;
                }


                // =========================
                // РОБОТА 2
                // Варіант 1
                // =========================
                case ID_WORK2:
                {
                    HWND hResult = GetDlgItem(
                        hwnd,
                        ID_RESULT
                    );

                    ShowNumberDialog(
                        hwnd,
                        hResult
                    );

                    break;
                }
            }

            break;
        }


        // Закриття головного вікна
        case WM_DESTROY:
        {
            PostQuitMessage(0);
            return 0;
        }
    }


    return DefWindowProcW(
        hwnd,
        uMsg,
        wParam,
        lParam
    );
}



// Головна функція Windows-застосунку
int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    // Ім'я класу головного вікна
    const wchar_t CLASS_NAME[] = L"Lab1Window";


    // Опис класу вікна
    WNDCLASSW wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    wc.hCursor = LoadCursorA(
        nullptr,
        IDC_ARROW
    );


    // Реєстрація класу головного вікна
    RegisterClassW(&wc);


    // =========================
    // Створення меню
    // =========================

    HMENU hMenu = CreateMenu();


    // Пункт "Робота1"
    AppendMenuW(
        hMenu,
        MF_STRING,
        ID_WORK1,
        L"Робота1"
    );


    // Пункт "Робота2"
    AppendMenuW(
        hMenu,
        MF_STRING,
        ID_WORK2,
        L"Робота2"
    );


    // =========================
    // Створення головного вікна
    // =========================

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Lab1",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        800,
        600,
        nullptr,
        hMenu,
        hInstance,
        nullptr
    );


    // Перевірка створення вікна
    if (hwnd == nullptr)
    {
        return 0;
    }


    // Відображаємо головне вікно
    ShowWindow(
        hwnd,
        nCmdShow
    );

    UpdateWindow(hwnd);


    // =========================
    // Цикл обробки повідомлень
    // =========================

    MSG msg = {};

    while (
        GetMessageW(
            &msg,
            nullptr,
            0,
            0
        ) > 0
    )
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }


    return 0;
}
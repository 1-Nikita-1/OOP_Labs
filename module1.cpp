#include "module1.h"

#include <windows.h>

// Ідентифікатори елементів діалогового вікна
#define ID_EDIT       2001
#define ID_BUTTON_OK  2002
#define ID_BUTTON_CANCEL 2003

// Дескриптор головного вікна
static HWND g_hParent = nullptr;

// Дескриптор елемента, куди виводиться результат
static HWND g_hResult = nullptr;


// Callback-функція діалогового вікна
static LRESULT CALLBACK TextDialogProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg)
    {
        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                // Кнопка "Так"
                case ID_BUTTON_OK:
                {
                    wchar_t text[512] = {};

                    GetWindowTextW(
                        GetDlgItem(hwnd, ID_EDIT),
                        text,
                        512
                    );

                    SetWindowTextW(
                        g_hResult,
                        text
                    );

                    DestroyWindow(hwnd);
                    EnableWindow(g_hParent, TRUE);
                    SetForegroundWindow(g_hParent);

                    return 0;
                }

                // Кнопка "Відміна"
                case ID_BUTTON_CANCEL:
                {
                    DestroyWindow(hwnd);
                    EnableWindow(g_hParent, TRUE);
                    SetForegroundWindow(g_hParent);

                    return 0;
                }
            }

            break;
        }

        case WM_CLOSE:
        {
            DestroyWindow(hwnd);
            EnableWindow(g_hParent, TRUE);
            SetForegroundWindow(g_hParent);

            return 0;
        }

        case WM_DESTROY:
            return 0;
    }

    return DefWindowProcW(
        hwnd,
        uMsg,
        wParam,
        lParam
    );
}


// Створення діалогового вікна
void ShowTextDialog(HWND hParent, HWND hResult)
{
    g_hParent = hParent;
    g_hResult = hResult;

    // Ім'я класу нашого діалогу
    const wchar_t CLASS_NAME[] = L"TextDialogClass";

    // Перевіряємо реєстрацію класу
    WNDCLASSW wc = {};

    wc.lpfnWndProc = TextDialogProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = reinterpret_cast<HBRUSH>(
        COLOR_BTNFACE + 1
    );

    RegisterClassW(&wc);

    // Створюємо вікно діалогу
    HWND hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        CLASS_NAME,
        L"Введення тексту",
        WS_CAPTION |
        WS_SYSMENU |
        WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        400,
        180,
        hParent,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    if (hwnd == nullptr)
    {
        return;
    }

    // Поле вводу
    CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD |
        WS_VISIBLE |
        WS_TABSTOP |
        ES_AUTOHSCROLL,
        20,
        25,
        345,
        30,
        hwnd,
        reinterpret_cast<HMENU>(ID_EDIT),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Кнопка "Так"
    CreateWindowExW(
        0,
        L"BUTTON",
        L"Так",
        WS_CHILD |
        WS_VISIBLE |
        WS_TABSTOP |
        BS_DEFPUSHBUTTON,
        100,
        75,
        90,
        30,
        hwnd,
        reinterpret_cast<HMENU>(ID_BUTTON_OK),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Кнопка "Відміна"
    CreateWindowExW(
        0,
        L"BUTTON",
        L"Відміна",
        WS_CHILD |
        WS_VISIBLE |
        WS_TABSTOP |
        BS_PUSHBUTTON,
        205,
        75,
        90,
        30,
        hwnd,
        reinterpret_cast<HMENU>(ID_BUTTON_CANCEL),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Забороняємо взаємодію з головним вікном,
    // допоки відкрит діалог
    EnableWindow(hParent, FALSE);

    SetFocus(
        GetDlgItem(hwnd, ID_EDIT)
    );

    // Модальний цикл діалогу
    MSG msg = {};

    while (IsWindow(hwnd) &&
           GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}
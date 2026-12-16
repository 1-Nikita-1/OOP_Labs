#include "module2.h"

#include <windows.h>

// Ідентифікатори елементів діалогу
#define ID_SCROLLBAR      2101
#define ID_NUMBER         2102
#define ID_BUTTON_OK      2103
#define ID_BUTTON_CANCEL  2104

// Дескриптори головного вікна та поля результатів
static HWND g_hParent = nullptr;
static HWND g_hResult = nullptr;

// Обране число
static int g_number = 1;


// Callback-функція діалогового вікна
static LRESULT CALLBACK NumberDialogProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg)
    {
        case WM_HSCROLL:
        {
            if ((HWND)lParam == GetDlgItem(hwnd, ID_SCROLLBAR))
            {
                int newPosition = g_number;

                switch (LOWORD(wParam))
                {
                    // Натискання стрілки вліво
                    case SB_LINELEFT:
                        newPosition--;
                        break;

                    // Натискання стрілки вправо
                    case SB_LINERIGHT:
                        newPosition++;
                        break;

                    // Натискання на область ліворуч від повзунка
                    case SB_PAGELEFT:
                        newPosition -= 10;
                        break;

                    // Натискання на область праворуч від повзунка
                    case SB_PAGERIGHT:
                        newPosition += 10;
                        break;

                    // Перетягування повзунка
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK:
                        newPosition = HIWORD(wParam);
                        break;
                }

                // Обмежуємо число діапазоном 1...100
                if (newPosition < 1)
                    newPosition = 1;

                if (newPosition > 100)
                    newPosition = 100;

                g_number = newPosition;

                // Оновлюємо положення повзунка
                SetScrollPos(
                    GetDlgItem(hwnd, ID_SCROLLBAR),
                    SB_CTL,
                    g_number,
                    TRUE
                );

                // Відображаємо обране число
                wchar_t text[20];

                wsprintfW(
                    text,
                    L"%d",
                    g_number
                );

                SetWindowTextW(
                    GetDlgItem(hwnd, ID_NUMBER),
                    text
                );

                return 0;
            }

            break;
        }

        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                // Кнопка "Так"
                case ID_BUTTON_OK:
                {
                    wchar_t text[20];

                    wsprintfW(
                        text,
                        L"%d",
                        g_number
                    );

                    // Передаєм число в головне вікно
                    SetWindowTextW(
                        g_hResult,
                        text
                    );

                    DestroyWindow(hwnd);

                    EnableWindow(
                        g_hParent,
                        TRUE
                    );

                    SetForegroundWindow(
                        g_hParent
                    );

                    return 0;
                }

                // Кнопка "Відміна"
                case ID_BUTTON_CANCEL:
                {
                    DestroyWindow(hwnd);

                    EnableWindow(
                        g_hParent,
                        TRUE
                    );

                    SetForegroundWindow(
                        g_hParent
                    );

                    return 0;
                }
            }

            break;
        }

        case WM_CLOSE:
        {
            DestroyWindow(hwnd);

            EnableWindow(
                g_hParent,
                TRUE
            );

            SetForegroundWindow(
                g_hParent
            );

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
void ShowNumberDialog(
    HWND hParent,
    HWND hResult)
{
    g_hParent = hParent;
    g_hResult = hResult;

    // Початкове значення
    g_number = 1;

    const wchar_t CLASS_NAME[] =
        L"NumberDialogClass";

    WNDCLASSW wc = {};

    wc.lpfnWndProc = NumberDialogProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorA(
        nullptr,
        IDC_ARROW
    );

    wc.hbrBackground =
        reinterpret_cast<HBRUSH>(
            COLOR_BTNFACE + 1
        );

    RegisterClassW(&wc);

    // Створюємо вікно
    HWND hwnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        CLASS_NAME,
        L"Вибір числа",
        WS_CAPTION |
        WS_SYSMENU |
        WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        400,
        200,
        hParent,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    if (hwnd == nullptr)
        return;

    // Напис
    CreateWindowExW(
        0,
        L"STATIC",
        L"Оберіть число від 1 до 100:",
        WS_CHILD |
        WS_VISIBLE |
        SS_CENTER,
        40,
        20,
        300,
        25,
        hwnd,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Поле с теперішнім числом
    CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"STATIC",
        L"1",
        WS_CHILD |
        WS_VISIBLE |
        SS_CENTER,
        160,
        50,
        80,
        25,
        hwnd,
        reinterpret_cast<HMENU>(ID_NUMBER),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Горизонтальний Scroll Bar
    CreateWindowExW(
        0,
        L"SCROLLBAR",
        nullptr,
        WS_CHILD |
        WS_VISIBLE |
        SBS_HORZ,
        40,
        85,
        300,
        25,
        hwnd,
        reinterpret_cast<HMENU>(ID_SCROLLBAR),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Налаштування Scroll Bar
    SCROLLINFO si = {};

    si.cbSize = sizeof(SCROLLINFO);
    si.fMask = SIF_RANGE | SIF_POS;
    si.nMin = 1;
    si.nMax = 100;
    si.nPos = 1;

    SetScrollInfo(
        GetDlgItem(hwnd, ID_SCROLLBAR),
        SB_CTL,
        &si,
        TRUE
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
        125,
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
        125,
        90,
        30,
        hwnd,
        reinterpret_cast<HMENU>(ID_BUTTON_CANCEL),
        GetModuleHandleW(nullptr),
        nullptr
    );

    // Блокуємо головне вікно
    EnableWindow(
        hParent,
        FALSE
    );

    // Модальный цикл
    MSG msg = {};

    while (
        IsWindow(hwnd) &&
        GetMessageW(
            &msg,
            nullptr,
            0,
            0
        ) > 0
    )
    {
        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}
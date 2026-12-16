#include <windows.h>
#include <windowsx.h>
#include <new>

#include "Shape.h"


// Параметри варіанта
const int N = 124;

// Масив геометричних фігур
Shape** pcshape = nullptr;
int shapeCount = 0;


// Ідентифікатори меню
#define ID_FILE_CLEAR  4001
#define ID_FILE_EXIT   4002

#define ID_OBJECT_POINT   4101
#define ID_OBJECT_LINE    4102
#define ID_OBJECT_RECT    4103
#define ID_OBJECT_ELLIPSE 4104

#define ID_HELP_ABOUT 4201


// Поточний тип фігури
ShapeType currentShape = TYPE_POINT;

HMENU hObjectsMenu = nullptr;

bool isDrawing = false;
POINT startPoint = {};
POINT currentPoint = {};

const wchar_t CLASS_NAME[] = L"Lab2Window";


// ==============================
// Робота з масивом
// ==============================

void ClearShapes()
{
    for (int i = 0; i < shapeCount; i++)
    {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }

    shapeCount = 0;
}


void AddShape(Shape* shape, HWND hwnd)
{
    if (!shape)
        return;

    if (shapeCount >= N)
    {
        delete shape;

        MessageBoxW(
            hwnd,
            L"Досягнуто максимальної кількості фігур (124).",
            L"Увага",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    pcshape[shapeCount++] = shape;
}


// ==============================
// Створення меню
// ==============================

HMENU CreateApplicationMenu()
{
    HMENU mainMenu = CreateMenu();
    HMENU fileMenu = CreatePopupMenu();
    HMENU objectsMenu = CreatePopupMenu();
    HMENU helpMenu = CreatePopupMenu();

    if (!mainMenu || !fileMenu || !objectsMenu || !helpMenu)
    {
        if (mainMenu) DestroyMenu(mainMenu);
        if (fileMenu) DestroyMenu(fileMenu);
        if (objectsMenu) DestroyMenu(objectsMenu);
        if (helpMenu) DestroyMenu(helpMenu);

        return nullptr;
    }

    // Меню "Файл"
    AppendMenuW(fileMenu, MF_STRING, ID_FILE_CLEAR, L"Очистити");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, ID_FILE_EXIT, L"Вихід");

    // Меню "Об'єкти"
    AppendMenuW(objectsMenu, MF_STRING, ID_OBJECT_POINT, L"Крапка");
    AppendMenuW(objectsMenu, MF_STRING, ID_OBJECT_LINE, L"Лінія");
    AppendMenuW(objectsMenu, MF_STRING, ID_OBJECT_RECT, L"Прямокутник");
    AppendMenuW(objectsMenu, MF_STRING, ID_OBJECT_ELLIPSE, L"Еліпс");

    // Меню "Довідка"
    AppendMenuW(helpMenu, MF_STRING, ID_HELP_ABOUT, L"Про програму");

    AppendMenuW(mainMenu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(fileMenu), L"Файл");

    AppendMenuW(mainMenu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(objectsMenu), L"Об'єкти");

    AppendMenuW(mainMenu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(helpMenu), L"Довідка");

    hObjectsMenu = objectsMenu;

    return mainMenu;
}


// ==============================
// Обробка повідомлень
// ==============================

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg)
    {
        case WM_CREATE:
        {
            pcshape = new (std::nothrow) Shape*[N]();

            if (!pcshape)
                return -1;

            break;
        }


        // Позначення поточної фігури в меню
        case WM_INITMENUPOPUP:
        {
            if ((HMENU)wParam == hObjectsMenu)
            {
                CheckMenuRadioItem(
                    hObjectsMenu,
                    ID_OBJECT_POINT,
                    ID_OBJECT_ELLIPSE,
                    ID_OBJECT_POINT + currentShape,
                    MF_BYCOMMAND
                );
            }

            break;
        }


        // Обробка команд меню
        case WM_COMMAND:
        {
            UINT id = LOWORD(wParam);

            if (id >= ID_OBJECT_POINT && id <= ID_OBJECT_ELLIPSE)
            {
                currentShape = static_cast<ShapeType>(
                    id - ID_OBJECT_POINT
                );

                return 0;
            }

            switch (id)
            {
                case ID_FILE_CLEAR:
                    ClearShapes();
                    InvalidateRect(hwnd, nullptr, TRUE);
                    return 0;

                case ID_FILE_EXIT:
                    DestroyWindow(hwnd);
                    return 0;

                case ID_HELP_ABOUT:
                    MessageBoxW(
                        hwnd,
                        L"Графічний редактор об'єктів.\n"
                        L"Лабораторна робота №2.\n"
                        L"Варіант №24.",
                        L"Про програму",
                        MB_OK | MB_ICONINFORMATION
                    );

                    return 0;
            }

            break;
        }


        // Початок малювання
        case WM_LBUTTONDOWN:
        {
            startPoint = {
                GET_X_LPARAM(lParam),
                GET_Y_LPARAM(lParam)
            };

            currentPoint = startPoint;
            isDrawing = true;

            SetCapture(hwnd);

            return 0;
        }


        // Переміщення курсора
        case WM_MOUSEMOVE:
        {
            if (isDrawing)
            {
                currentPoint = {
                    GET_X_LPARAM(lParam),
                    GET_Y_LPARAM(lParam)
                };

                InvalidateRect(hwnd, nullptr, TRUE);
            }

            return 0;
        }


        // Завершення малювання
        case WM_LBUTTONUP:
        {
            if (isDrawing)
            {
                currentPoint = {
                    GET_X_LPARAM(lParam),
                    GET_Y_LPARAM(lParam)
                };

                isDrawing = false;
                ReleaseCapture();

                AddShape(
                    CreateShape(currentShape, startPoint, currentPoint),
                    hwnd
                );

                InvalidateRect(hwnd, nullptr, TRUE);
            }

            return 0;
        }


        // Втрата захоплення миші
        case WM_CAPTURECHANGED:
        case WM_CANCELMODE:
        {
            isDrawing = false;
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }


        // Відображення фігур
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            for (int i = 0; i < shapeCount; i++)
                pcshape[i]->Show(hdc);

            if (isDrawing)
            {
                DrawShapePreview(
                    hdc,
                    currentShape,
                    startPoint,
                    currentPoint
                );
            }

            EndPaint(hwnd, &ps);

            return 0;
        }


        // Закриття програми
        case WM_DESTROY:
        {
            ClearShapes();

            delete[] pcshape;
            pcshape = nullptr;

            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}


// ==============================
// Головна функція програми
// ==============================

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    WNDCLASSW wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassW(&wc))
        return 0;

    HMENU menu = CreateApplicationMenu();

    if (!menu)
        return 0;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Lab2 - Графічний редактор об'єктів",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1000,
        700,
        nullptr,
        menu,
        hInstance,
        nullptr
    );

    if (!hwnd)
    {
        DestroyMenu(menu);
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};

    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}
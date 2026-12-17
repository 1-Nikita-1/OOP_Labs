#include "Editor.h"

#include <windowsx.h>


// Ідентифікатори команд
enum
{
    ID_FILE_EXIT = 4001,

    ID_OBJECT_POINT = 4101,
    ID_OBJECT_LINE,
    ID_OBJECT_RECT,
    ID_OBJECT_ELLIPSE,
    ID_OBJECT_LINE_CIRCLES,
    ID_OBJECT_CUBE,

    ID_HELP_ABOUT = 4201
};

static const wchar_t WINDOW_CLASS[] = L"Lab4EditorWindow";


// ==============================
// Малювання значків Toolbar
// ==============================

static bool DrawToolIcon(HDC hdc, ShapeType type)
{
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));

    if (!pen)
        return false;

    HGDIOBJ oldPen = SelectObject(hdc, pen);

    HGDIOBJ oldBrush = SelectObject(
        hdc,
        GetStockObject(NULL_BRUSH)
    );

    bool success = true;

    switch (type)
    {
        case TYPE_POINT:
        {
            HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));

            if (brush)
            {
                HGDIOBJ old = SelectObject(hdc, brush);
                Ellipse(hdc, 8, 8, 16, 16);
                SelectObject(hdc, old);
                DeleteObject(brush);
            }
            else
                success = false;

            break;
        }

        case TYPE_LINE:
            MoveToEx(hdc, 3, 20, nullptr);
            LineTo(hdc, 21, 4);
            break;

        case TYPE_RECT:
            Rectangle(hdc, 4, 4, 20, 20);
            break;

        case TYPE_ELLIPSE:
            Ellipse(hdc, 3, 6, 21, 18);
            break;

        case TYPE_LINE_CIRCLES:
        {
            MoveToEx(hdc, 3, 18, nullptr);
            LineTo(hdc, 21, 6);

            Ellipse(hdc, 3, 15, 9, 21);
            Ellipse(hdc, 9, 10, 15, 16);
            Ellipse(hdc, 15, 5, 21, 11);

            break;
        }

        case TYPE_CUBE:
        {
            Rectangle(hdc, 3, 7, 15, 20);
            Rectangle(hdc, 9, 3, 21, 16);

            MoveToEx(hdc, 3, 7, nullptr);
            LineTo(hdc, 9, 3);

            MoveToEx(hdc, 15, 7, nullptr);
            LineTo(hdc, 21, 3);

            MoveToEx(hdc, 3, 20, nullptr);
            LineTo(hdc, 9, 16);

            MoveToEx(hdc, 15, 20, nullptr);
            LineTo(hdc, 21, 16);

            break;
        }
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);

    return success;
}


// ==============================
// Створення меню
// ==============================

HMENU MyEditor::CreateApplicationMenu()
{
    HMENU menu = CreateMenu();

    HMENU file = CreatePopupMenu();
    HMENU objects = CreatePopupMenu();
    HMENU help = CreatePopupMenu();

    if (!menu || !file || !objects || !help)
    {
        if (menu) DestroyMenu(menu);
        if (file) DestroyMenu(file);
        if (objects) DestroyMenu(objects);
        if (help) DestroyMenu(help);

        return nullptr;
    }

    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"Вихід");

    AppendMenuW(objects, MF_STRING, ID_OBJECT_POINT, L"Крапка");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_LINE, L"Лінія");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_RECT, L"Прямокутник");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_ELLIPSE, L"Еліпс");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_LINE_CIRCLES, L"Лінія з кружечками");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_CUBE, L"Каркас куба");

    AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, L"Про програму");

    AppendMenuW(
        menu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(file),
        L"Файл"
    );

    AppendMenuW(
        menu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(objects),
        L"Об'єкти"
    );

    AppendMenuW(
        menu, MF_POPUP,
        reinterpret_cast<UINT_PTR>(help),
        L"Довідка"
    );

    return menu;
}


// ==============================
// Створення списку зображень
// ==============================

HIMAGELIST MyEditor::CreateToolbarImages()
{
    const int SIZE = 24;

    HIMAGELIST images = ImageList_Create(
        SIZE,
        SIZE,
        ILC_COLOR32 | ILC_MASK,
        6,
        0
    );

    if (!images)
        return nullptr;

    HDC screen = GetDC(hwnd);

    if (!screen)
    {
        ImageList_Destroy(images);
        return nullptr;
    }

    HDC memory = CreateCompatibleDC(screen);

    if (!memory)
    {
        ReleaseDC(hwnd, screen);
        ImageList_Destroy(images);
        return nullptr;
    }

    bool success = true;

    for (int i = 0; i < 6; i++)
    {
        HBITMAP bitmap = CreateCompatibleBitmap(
            screen, SIZE, SIZE
        );

        if (!bitmap)
        {
            success = false;
            break;
        }

        HGDIOBJ oldBitmap = SelectObject(memory, bitmap);

        RECT area = { 0, 0, SIZE, SIZE };

        // Білий фон для прозорості
        FillRect(
            memory,
            &area,
            (HBRUSH)GetStockObject(WHITE_BRUSH)
        );

        // Малювання відповідної фігури
        if (!DrawToolIcon(
            memory,
            static_cast<ShapeType>(i)
        ))
        {
            success = false;
        }

        SelectObject(memory, oldBitmap);

        if (success && ImageList_AddMasked(
            images,
            bitmap,
            RGB(255, 255, 255)
        ) < 0)
        {
            success = false;
        }

        DeleteObject(bitmap);

        if (!success)
            break;
    }

    DeleteDC(memory);
    ReleaseDC(hwnd, screen);

    if (!success || ImageList_GetImageCount(images) != 6)
    {
        ImageList_Destroy(images);
        return nullptr;
    }

    return images;
}


// ==============================
// Створення Toolbar
// ==============================

bool MyEditor::CreateToolbar()
{
    toolbar = CreateWindowExW(
        0,
        TOOLBARCLASSNAMEW,
        nullptr,
        WS_CHILD |
        WS_VISIBLE |
        TBSTYLE_FLAT |
        TBSTYLE_TOOLTIPS |
        CCS_TOP,
        0, 0, 0, 0,
        hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(1)),
        hInstance,
        nullptr
    );

    if (!toolbar)
        return false;

    // Використання Unicode-повідомлень
    SendMessageW(toolbar, CCM_SETUNICODEFORMAT, TRUE, 0);

    SendMessageW(
        toolbar,
        TB_BUTTONSTRUCTSIZE,
        sizeof(TBBUTTON),
        0
    );

    SendMessageW(
        toolbar,
        TB_SETBITMAPSIZE,
        0,
        MAKELONG(24, 24)
    );

    SendMessageW(
        toolbar,
        TB_SETBUTTONSIZE,
        0,
        MAKELONG(32, 32)
    );

    imageList = CreateToolbarImages();

    if (!imageList)
        return false;

    SendMessageW(
        toolbar,
        TB_SETIMAGELIST,
        0,
        reinterpret_cast<LPARAM>(imageList)
    );

    const UINT commands[6] =
    {
        ID_OBJECT_POINT,
        ID_OBJECT_LINE,
        ID_OBJECT_RECT,
        ID_OBJECT_ELLIPSE,
        ID_OBJECT_LINE_CIRCLES,
        ID_OBJECT_CUBE
    };

    TBBUTTON buttons[6] = {};

    for (int i = 0; i < 6; i++)
    {
        buttons[i].iBitmap = i;
        buttons[i].idCommand = commands[i];
        buttons[i].fsState = TBSTATE_ENABLED;
        buttons[i].fsStyle = BTNS_CHECKGROUP;
        buttons[i].iString = -1;
    }

    if (!SendMessageW(
        toolbar,
        TB_ADDBUTTONSW,
        6,
        reinterpret_cast<LPARAM>(buttons)
    ))
    {
        return false;
    }

    SendMessageW(
        toolbar,
        TB_CHECKBUTTON,
        ID_OBJECT_POINT,
        MAKELONG(TRUE, 0)
    );

    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);

    return true;
}


// ==============================
// Заголовок вікна
// ==============================

void MyEditor::UpdateTitle()
{
    const wchar_t* names[6] =
    {
        L"Крапка",
        L"Лінія",
        L"Прямокутник",
        L"Еліпс",
        L"Лінія з кружечками",
        L"Каркас куба"
    };

    wchar_t title[120];

    wsprintfW(
        title,
        L"Lab4 - %s",
        names[currentShape]
    );

    SetWindowTextW(hwnd, title);
}


// ==============================
// Робота з масивом
// ==============================

void MyEditor::AddShape(Shape* shape)
{
    if (!shape)
        return;

    if (shapeCount >= MAX_SHAPES)
    {
        delete shape;

        MessageBoxW(
            hwnd,
            L"Досягнуто максимальної кількості об'єктів (125).",
            L"Увага",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    pcshape[shapeCount++] = shape;
}


void MyEditor::ClearShapes()
{
    for (int i = 0; i < shapeCount; i++)
    {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }

    shapeCount = 0;
}


// ==============================
// Обробка повідомлень
// ==============================

LRESULT MyEditor::OnCreate()
{
    if (!CreateToolbar())
        return -1;

    UpdateTitle();

    return 0;
}


LRESULT MyEditor::OnCommand(WPARAM wParam)
{
    UINT id = LOWORD(wParam);

    // Вибір фігури через меню або Toolbar
    if (id >= ID_OBJECT_POINT && id <= ID_OBJECT_CUBE)
    {
        currentShape = static_cast<ShapeType>(
            id - ID_OBJECT_POINT
        );

        SendMessageW(
            toolbar,
            TB_CHECKBUTTON,
            id,
            MAKELONG(TRUE, 0)
        );

        UpdateTitle();

        return 0;
    }

    switch (id)
    {
        case ID_FILE_EXIT:
            DestroyWindow(hwnd);
            break;

        case ID_HELP_ABOUT:
            MessageBoxW(
                hwnd,
                L"Графічний редактор об'єктів.\n"
                L"Лабораторна робота №4.\n"
                L"Варіант №24.",
                L"Про програму",
                MB_OK | MB_ICONINFORMATION
            );
            break;
    }

    return 0;
}


// ==============================
// Підказки Toolbar
// ==============================

LRESULT MyEditor::OnNotify(LPARAM lParam)
{
    NMHDR* header = reinterpret_cast<NMHDR*>(lParam);

    if (!header ||
        header->hwndFrom != toolbar ||
        header->code != TBN_GETINFOTIPW)
    {
        return 0;
    }

    NMTBGETINFOTIPW* info =
        reinterpret_cast<NMTBGETINFOTIPW*>(lParam);

    const wchar_t* tips[6] =
    {
        L"Крапка",
        L"Лінія",
        L"Прямокутник",
        L"Еліпс",
        L"Лінія з кружечками",
        L"Каркас куба"
    };

    UINT id = static_cast<UINT>(info->iItem);

    if (id >= ID_OBJECT_POINT &&
        id <= ID_OBJECT_CUBE &&
        info->pszText &&
        info->cchTextMax > 0)
    {
        lstrcpynW(
            info->pszText,
            tips[id - ID_OBJECT_POINT],
            info->cchTextMax
        );
    }

    return 0;
}


// ==============================
// Робота з мишею
// ==============================

LRESULT MyEditor::OnLButtonDown(LPARAM lParam)
{
    startPoint.x = GET_X_LPARAM(lParam);
    startPoint.y = GET_Y_LPARAM(lParam);

    currentPoint = startPoint;
    isDrawing = true;

    SetCapture(hwnd);

    return 0;
}


LRESULT MyEditor::OnMouseMove(LPARAM lParam)
{
    if (isDrawing)
    {
        currentPoint.x = GET_X_LPARAM(lParam);
        currentPoint.y = GET_Y_LPARAM(lParam);

        InvalidateRect(hwnd, nullptr, TRUE);
    }

    return 0;
}


LRESULT MyEditor::OnLButtonUp(LPARAM lParam)
{
    if (isDrawing)
    {
        currentPoint.x = GET_X_LPARAM(lParam);
        currentPoint.y = GET_Y_LPARAM(lParam);

        isDrawing = false;

        if (GetCapture() == hwnd)
            ReleaseCapture();

        AddShape(
            CreateShape(
                currentShape,
                startPoint,
                currentPoint
            )
        );

        InvalidateRect(hwnd, nullptr, TRUE);
    }

    return 0;
}


// ==============================
// Відображення об'єктів
// ==============================

LRESULT MyEditor::OnPaint()
{
    PAINTSTRUCT ps;

    HDC hdc = BeginPaint(hwnd, &ps);

    for (int i = 0; i < shapeCount; i++)
    {
        if (pcshape[i])
            pcshape[i]->Show(hdc);
    }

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


// ==============================
// Очищення ресурсів
// ==============================

void MyEditor::Cleanup()
{
    ClearShapes();

    if (toolbar && IsWindow(toolbar))
    {
        SendMessageW(
            toolbar,
            TB_SETIMAGELIST,
            0,
            0
        );

        DestroyWindow(toolbar);
    }

    toolbar = nullptr;

    if (imageList)
    {
        ImageList_Destroy(imageList);
        imageList = nullptr;
    }

    if (mainMenu)
    {
        if (hwnd && IsWindow(hwnd))
            SetMenu(hwnd, nullptr);

        DestroyMenu(mainMenu);
        mainMenu = nullptr;
    }
}


// Деструктор редактора
MyEditor::~MyEditor()
{
    if (hwnd && IsWindow(hwnd))
        DestroyWindow(hwnd);

    Cleanup();
}


// ==============================
// Загальний обробник повідомлень
// ==============================

LRESULT MyEditor::HandleMessage(
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
            return OnCreate();

        case WM_COMMAND:
            return OnCommand(wParam);

        case WM_NOTIFY:
            return OnNotify(lParam);

        case WM_LBUTTONDOWN:
            return OnLButtonDown(lParam);

        case WM_MOUSEMOVE:
            return OnMouseMove(lParam);

        case WM_LBUTTONUP:
            return OnLButtonUp(lParam);

        case WM_PAINT:
            return OnPaint();

        case WM_SIZE:
            if (toolbar)
                SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);

            return 0;

        case WM_CAPTURECHANGED:
        case WM_CANCELMODE:
            isDrawing = false;
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;

        case WM_DESTROY:
            Cleanup();
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(
        hwnd,
        message,
        wParam,
        lParam
    );
}


// ==============================
// Статичний callback Windows
// ==============================

LRESULT CALLBACK MyEditor::WindowProc(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    MyEditor* editor = reinterpret_cast<MyEditor*>(
        GetWindowLongPtrW(window, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        CREATESTRUCTW* info =
            reinterpret_cast<CREATESTRUCTW*>(lParam);

        editor = static_cast<MyEditor*>(info->lpCreateParams);

        if (!editor)
            return FALSE;

        editor->hwnd = window;

        SetWindowLongPtrW(
            window,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(editor)
        );
    }

    if (!editor)
    {
        return DefWindowProcW(
            window,
            message,
            wParam,
            lParam
        );
    }

    LRESULT result = editor->HandleMessage(
        message,
        wParam,
        lParam
    );

    if (message == WM_NCDESTROY)
    {
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        editor->hwnd = nullptr;
    }

    return result;
}


// ==============================
// Запуск редактора
// ==============================

int MyEditor::Run(HINSTANCE instance, int nCmdShow)
{
    hInstance = instance;

    INITCOMMONCONTROLSEX controls = {};

    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_BAR_CLASSES;

    if (!InitCommonControlsEx(&controls))
        return 1;

    WNDCLASSW wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = WINDOW_CLASS;

    wc.hCursor = LoadCursorW(
        nullptr,
        MAKEINTRESOURCEW(32512)
    );

    wc.hIcon = LoadIconW(
        nullptr,
        MAKEINTRESOURCEW(32512)
    );

    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassW(&wc))
        return 1;

    mainMenu = CreateApplicationMenu();

    if (!mainMenu)
        return 1;

    HWND mainWindow = CreateWindowExW(
        0,
        WINDOW_CLASS,
        L"Lab4",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1000,
        700,
        nullptr,
        mainMenu,
        hInstance,
        this
    );

    if (!mainWindow)
    {
        Cleanup();
        return 1;
    }

    ShowWindow(mainWindow, nCmdShow);
    UpdateWindow(mainWindow);

    MSG msg = {};
    BOOL result;

    while ((result = GetMessageW(
        &msg,
        nullptr,
        0,
        0
    )) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return result == -1 ? 1 : static_cast<int>(msg.wParam);
}
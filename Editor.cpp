#include "Editor.h"

#include <windowsx.h>

// Ідентифікатори команд меню та кнопок Toolbar.
enum
{
    ID_FILE_CLEAR = 4001,
    ID_FILE_EXIT = 4002,
    ID_OBJECT_POINT = 4101,
    ID_OBJECT_LINE = 4102,
    ID_OBJECT_RECT = 4103,
    ID_OBJECT_ELLIPSE = 4104,
    ID_HELP_ABOUT = 4201
};

static const wchar_t WINDOW_CLASS[] = L"Lab3EditorWindow";


// Створення меню Файл — Об'єкти — Довідка.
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

    AppendMenuW(file, MF_STRING, ID_FILE_CLEAR, L"Очистити");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"Вихід");

    AppendMenuW(objects, MF_STRING, ID_OBJECT_POINT, L"Крапка");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_LINE, L"Лінія");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_RECT, L"Прямокутник");
    AppendMenuW(objects, MF_STRING, ID_OBJECT_ELLIPSE, L"Еліпс");

    AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, L"Про програму");

    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"Файл");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(objects), L"Об'єкти");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Довідка");

    return menu;
}


// Створення чотирьох власних зображень для Toolbar.
HIMAGELIST MyEditor::CreateToolbarImages()
{
    constexpr int ICON_SIZE = 24;

    HIMAGELIST images = ImageList_Create(
        ICON_SIZE, ICON_SIZE, ILC_COLOR32 | ILC_MASK, 4, 0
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

    for (int i = 0; i < 4 && success; ++i)
    {
        HBITMAP bitmap = CreateCompatibleBitmap(screen, ICON_SIZE, ICON_SIZE);
        if (!bitmap)
        {
            success = false;
            break;
        }

        HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
        RECT area = { 0, 0, ICON_SIZE, ICON_SIZE };
        FillRect(memory, &area, (HBRUSH)GetStockObject(WHITE_BRUSH));

        HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
        if (!pen)
        {
            SelectObject(memory, oldBitmap);
            DeleteObject(bitmap);
            success = false;
            break;
        }

        HGDIOBJ oldPen = SelectObject(memory, pen);
        HGDIOBJ oldBrush = SelectObject(memory, GetStockObject(NULL_BRUSH));

        switch (i)
        {
            case TYPE_POINT:
            {
                HBRUSH pointBrush = CreateSolidBrush(RGB(0, 0, 0));
                if (pointBrush)
                {
                    HGDIOBJ previousBrush = SelectObject(memory, pointBrush);
                    Ellipse(memory, 8, 8, 16, 16);
                    SelectObject(memory, previousBrush);
                    DeleteObject(pointBrush);
                }
                else
                {
                    success = false;
                }
                break;
            }

            case TYPE_LINE:
                MoveToEx(memory, 3, 20, nullptr);
                LineTo(memory, 21, 4);
                break;

            case TYPE_RECT:
                Rectangle(memory, 4, 4, 20, 20);
                break;

            case TYPE_ELLIPSE:
                Ellipse(memory, 3, 6, 21, 18);
                break;
        }

        SelectObject(memory, oldBrush);
        SelectObject(memory, oldPen);
        SelectObject(memory, oldBitmap);
        DeleteObject(pen);

        if (success && ImageList_AddMasked(images, bitmap, RGB(255, 255, 255)) < 0)
            success = false;

        DeleteObject(bitmap);
    }

    DeleteDC(memory);
    ReleaseDC(hwnd, screen);

    if (!success || ImageList_GetImageCount(images) != 4)
    {
        ImageList_Destroy(images);
        return nullptr;
    }

    return images;
}


// Створення Toolbar та додавання кнопок із зображеннями.
bool MyEditor::CreateToolbar()
{
    toolbar = CreateWindowExW(
        0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP,
        0, 0, 0, 0,
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(1)),
        hInstance, nullptr
    );
    if (!toolbar)
        return false;

    SendMessageW(toolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(toolbar, TB_SETBITMAPSIZE, 0, MAKELONG(24, 24));
    SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELONG(32, 32));

    imageList = CreateToolbarImages();
    if (!imageList)
        return false;

    SendMessageW(toolbar, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(imageList));

    const UINT commands[4] = {
        ID_OBJECT_POINT, ID_OBJECT_LINE, ID_OBJECT_RECT, ID_OBJECT_ELLIPSE
    };

    TBBUTTON buttons[4] = {};
    for (int i = 0; i < 4; ++i)
    {
        buttons[i].iBitmap = i;
        buttons[i].idCommand = commands[i];
        buttons[i].fsState = TBSTATE_ENABLED;
        buttons[i].fsStyle = BTNS_BUTTON | BTNS_CHECKGROUP;
        buttons[i].iString = -1;
    }

    if (!SendMessageW(toolbar, TB_ADDBUTTONSW, 4, reinterpret_cast<LPARAM>(buttons)))
        return false;

    SendMessageW(toolbar, TB_CHECKBUTTON, ID_OBJECT_POINT, MAKELONG(TRUE, 0));
    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    return true;
}


// Відображення поточного інструмента у заголовку вікна.
void MyEditor::UpdateTitle()
{
    const wchar_t* names[] = {
        L"Крапка", L"Лінія", L"Прямокутник", L"Еліпс"
    };

    wchar_t title[100];
    wsprintfW(title, L"Lab3 - %s", names[currentShape]);
    SetWindowTextW(hwnd, title);
}

void MyEditor::AddShape(Shape* shape)
{
    if (!shape)
        return;

    if (shapeCount >= MAX_SHAPES)
    {
        delete shape;
        MessageBoxW(hwnd, L"Досягнуто максимальної кількості фігур (125).",
                    L"Увага", MB_OK | MB_ICONWARNING);
        return;
    }

    pcshape[shapeCount++] = shape;
}

void MyEditor::ClearShapes()
{
    for (int i = 0; i < shapeCount; ++i)
    {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
}

LRESULT MyEditor::OnCreate()
{
    if (!CreateToolbar())
    {
        Cleanup();
        return -1;
    }

    UpdateTitle();
    return 0;
}


// Однакові ідентифікатори команд використовуються меню та Toolbar.
LRESULT MyEditor::OnCommand(WPARAM wParam)
{
    const UINT id = LOWORD(wParam);

    if (id >= ID_OBJECT_POINT && id <= ID_OBJECT_ELLIPSE)
    {
        currentShape = static_cast<ShapeType>(id - ID_OBJECT_POINT);
        if (toolbar)
            SendMessageW(toolbar, TB_CHECKBUTTON, id, MAKELONG(TRUE, 0));
        UpdateTitle();
        return 0;
    }

    switch (id)
    {
        case ID_FILE_CLEAR:
            ClearShapes();
            InvalidateRect(hwnd, nullptr, TRUE);
            break;

        case ID_FILE_EXIT:
            DestroyWindow(hwnd);
            break;

        case ID_HELP_ABOUT:
            MessageBoxW(hwnd,
                L"Графічний редактор об'єктів.\nЛабораторна робота №3.\nВаріант №25.",
                L"Про програму", MB_OK | MB_ICONINFORMATION);
            break;
    }

    return 0;
}


// Обробка підказок для графічних кнопок Toolbar.
LRESULT MyEditor::OnNotify(LPARAM lParam)
{
    NMHDR* header = reinterpret_cast<NMHDR*>(lParam);
    if (!header || header->hwndFrom != toolbar || header->code != TBN_GETINFOTIPW)
        return 0;

    NMTBGETINFOTIPW* info = reinterpret_cast<NMTBGETINFOTIPW*>(lParam);
    const wchar_t* tip = nullptr;

    switch (info->iItem)
    {
        case ID_OBJECT_POINT:   tip = L"Крапка"; break;
        case ID_OBJECT_LINE:    tip = L"Лінія"; break;
        case ID_OBJECT_RECT:    tip = L"Прямокутник"; break;
        case ID_OBJECT_ELLIPSE: tip = L"Еліпс"; break;
    }

    if (tip && info->pszText && info->cchTextMax > 0)
        lstrcpynW(info->pszText, tip, info->cchTextMax);

    return 0;
}

LRESULT MyEditor::OnLButtonDown(LPARAM lParam)
{
    startPoint = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    currentPoint = startPoint;
    isDrawing = true;
    SetCapture(hwnd);
    return 0;
}

LRESULT MyEditor::OnMouseMove(LPARAM lParam)
{
    if (isDrawing)
    {
        currentPoint = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    return 0;
}

LRESULT MyEditor::OnLButtonUp(LPARAM lParam)
{
    if (isDrawing)
    {
        currentPoint = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        isDrawing = false;
        if (GetCapture() == hwnd)
            ReleaseCapture();

        AddShape(CreateShape(currentShape, startPoint, currentPoint));
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    return 0;
}

LRESULT MyEditor::OnPaint()
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    for (int i = 0; i < shapeCount; ++i)
    {
        if (pcshape[i])
            pcshape[i]->Show(hdc);
    }

    if (isDrawing)
        DrawShapePreview(hdc, currentShape, startPoint, currentPoint);

    EndPaint(hwnd, &ps);
    return 0;
}

LRESULT MyEditor::OnSize()
{
    if (toolbar)
        SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    return 0;
}


// Звільнення створених об'єктів та ресурсів Toolbar.
void MyEditor::Cleanup()
{
    ClearShapes();

    if (toolbar && IsWindow(toolbar))
    {
        SendMessageW(toolbar, TB_SETIMAGELIST, 0, 0);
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

LRESULT MyEditor::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:         return OnCreate();
        case WM_COMMAND:        return OnCommand(wParam);
        case WM_NOTIFY:         return OnNotify(lParam);
        case WM_LBUTTONDOWN:    return OnLButtonDown(lParam);
        case WM_MOUSEMOVE:      return OnMouseMove(lParam);
        case WM_LBUTTONUP:      return OnLButtonUp(lParam);
        case WM_PAINT:          return OnPaint();
        case WM_SIZE:           return OnSize();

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

    return DefWindowProcW(hwnd, message, wParam, lParam);
}


// Статичний callback Windows передає повідомлення методам об'єкта.
LRESULT CALLBACK MyEditor::WindowProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MyEditor* editor = reinterpret_cast<MyEditor*>(
        GetWindowLongPtrW(window, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        CREATESTRUCTW* createInfo = reinterpret_cast<CREATESTRUCTW*>(lParam);
        editor = static_cast<MyEditor*>(createInfo->lpCreateParams);
        if (!editor)
            return FALSE;

        editor->hwnd = window;
        SetWindowLongPtrW(
            window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(editor)
        );
    }

    if (!editor)
        return DefWindowProcW(window, message, wParam, lParam);

    LRESULT result = editor->HandleMessage(message, wParam, lParam);

    if (message == WM_NCDESTROY)
    {
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        editor->hwnd = nullptr;
    }

    return result;
}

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
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassW(&wc))
        return 1;

    mainMenu = CreateApplicationMenu();
    if (!mainMenu)
        return 1;

    HWND mainWindow = CreateWindowExW(
        0, WINDOW_CLASS, L"Lab3",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700,
        nullptr, mainMenu, hInstance, this
    );

    if (!mainWindow)
    {
        DestroyMenu(mainMenu);
        mainMenu = nullptr;
        return 1;
    }

    ShowWindow(mainWindow, nCmdShow);
    UpdateWindow(mainWindow);

    MSG msg = {};
    BOOL result;
    while ((result = GetMessageW(&msg, nullptr, 0, 0)) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return result == -1 ? 1 : static_cast<int>(msg.wParam);
}
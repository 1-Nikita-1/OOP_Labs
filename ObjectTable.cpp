
#include "ObjectTable.h"

#include <commctrl.h>
#include <cstring>

namespace
{
    constexpr int ID_TABLE_LIST = 5101;
    constexpr int ID_TABLE_DELETE = 5102;
    constexpr int ID_TABLE_CLOSE = 5103;

    constexpr int DIALOG_WIDTH = 340;
    constexpr int DIALOG_HEIGHT = 220;

    constexpr int DELETE_BUTTON_WIDTH = 210;
    constexpr int CLOSE_BUTTON_WIDTH = 100;
    constexpr int BUTTON_HEIGHT = 28;
    constexpr int BUTTON_MARGIN = 8;
}

ObjectTable::~ObjectTable()
{
    Destroy();
}


bool ObjectTable::Create(
    HINSTANCE hInstance,
    HWND parent,
    ObjectTableCallback eventCallback,
    void* context)
{
    instance = hInstance;
    owner = parent;
    callback = eventCallback;
    callbackContext = context;

    if (dialog && IsWindow(dialog))
        return true;

    alignas(DWORD) BYTE buffer[512] = {};
    DLGTEMPLATE* templateData =
        reinterpret_cast<DLGTEMPLATE*>(buffer);

    templateData->style =
        WS_POPUP |
        WS_CAPTION |
        WS_SYSMENU |
        WS_THICKFRAME |
        DS_SETFONT;

    templateData->dwExtendedStyle = WS_EX_TOOLWINDOW;
    templateData->cdit = 0;
    templateData->x = 10;
    templateData->y = 10;
    templateData->cx = DIALOG_WIDTH;
    templateData->cy = DIALOG_HEIGHT;

    WORD* cursor = reinterpret_cast<WORD*>(templateData + 1);

    *cursor++ = 0;
    *cursor++ = 0;

    const wchar_t title[] = L"Таблиця об'єктів";
    std::memcpy(cursor, title, sizeof(title));
    cursor += sizeof(title) / sizeof(WORD);

    *cursor++ = 9;

    const wchar_t fontName[] = L"MS Shell Dlg";
    std::memcpy(cursor, fontName, sizeof(fontName));

    dialog = CreateDialogIndirectParamW(
        instance,
        templateData,
        owner,
        DialogProc,
        reinterpret_cast<LPARAM>(this)
    );

    return dialog != nullptr;
}


void ObjectTable::Show()
{
    if (dialog && IsWindow(dialog))
    {
        ShowWindow(dialog, SW_SHOW);
        SetForegroundWindow(dialog);
    }
}


void ObjectTable::Hide()
{
    if (dialog && IsWindow(dialog))
        ShowWindow(dialog, SW_HIDE);
}


void ObjectTable::Toggle()
{
    if (IsVisible())
        Hide();
    else
        Show();
}


void ObjectTable::Destroy()
{
    if (dialog && IsWindow(dialog))
        DestroyWindow(dialog);

    dialog = nullptr;
    listView = nullptr;
    deleteButton = nullptr;
    closeButton = nullptr;
    owner = nullptr;
}


bool ObjectTable::IsVisible() const
{
    return dialog && IsWindow(dialog) && IsWindowVisible(dialog);
}


void ObjectTable::Refresh(const ObjectTableRow* rows, int count)
{
    if (!listView || !IsWindow(listView))
        return;

    SendMessageW(listView, LVM_DELETEALLITEMS, 0, 0);

    if (!rows || count <= 0)
        return;

    for (int i = 0; i < count; i++)
    {
        LVITEMW item = {};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<LPWSTR>(rows[i].number);

        int row = static_cast<int>(
            SendMessageW(
                listView,
                LVM_INSERTITEMW,
                0,
                reinterpret_cast<LPARAM>(&item)
            )
        );

        if (row >= 0)
        {
            LVITEMW subItem = {};

            subItem.iSubItem = 1;
            subItem.pszText = const_cast<LPWSTR>(rows[i].type);

            SendMessageW(
                listView,
                LVM_SETITEMTEXTW,
                static_cast<WPARAM>(row),
                reinterpret_cast<LPARAM>(&subItem)
            );

            subItem.iSubItem = 2;
            subItem.pszText = const_cast<LPWSTR>(rows[i].coordinates);

            SendMessageW(
                listView,
                LVM_SETITEMTEXTW,
                static_cast<WPARAM>(row),
                reinterpret_cast<LPARAM>(&subItem)
            );
        }
    }
}


bool ObjectTable::PreTranslateMessage(MSG* message) const
{
    return dialog && IsWindow(dialog) && IsWindowVisible(dialog) &&
        IsDialogMessageW(dialog, message);
}


void ObjectTable::Notify(ObjectTableEvent event, int rowIndex)
{
    if (callback)
        callback(callbackContext, event, rowIndex);
}


void ObjectTable::OnInitDialog()
{
    listView = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS,
        8, 8, 460, 280,
        dialog,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TABLE_LIST)),
        instance,
        nullptr
    );

    if (listView)
    {
        SendMessageW(
            listView,
            LVM_SETEXTENDEDLISTVIEWSTYLE,
            0,
            LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES
        );

        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

        column.pszText = const_cast<LPWSTR>(L"№");
        column.cx = 45;
        column.iSubItem = 0;

        SendMessageW(
            listView,
            LVM_INSERTCOLUMNW,
            0,
            reinterpret_cast<LPARAM>(&column)
        );

        column.pszText = const_cast<LPWSTR>(L"Тип об'єкта");
        column.cx = 160;
        column.iSubItem = 1;

        SendMessageW(
            listView,
            LVM_INSERTCOLUMNW,
            1,
            reinterpret_cast<LPARAM>(&column)
        );

        column.pszText = const_cast<LPWSTR>(L"Координати");
        column.cx = 230;
        column.iSubItem = 2;

        SendMessageW(
            listView,
            LVM_INSERTCOLUMNW,
            2,
            reinterpret_cast<LPARAM>(&column)
        );
    }

    deleteButton = CreateWindowExW(
        0,
        L"BUTTON",
        L"Видалити об'єкт",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_CENTER,
        8, 296, DELETE_BUTTON_WIDTH, BUTTON_HEIGHT,
        dialog,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TABLE_DELETE)),
        instance,
        nullptr
    );

    closeButton = CreateWindowExW(
        0,
        L"BUTTON",
        L"Закрити",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_CENTER,
        378, 296, CLOSE_BUTTON_WIDTH, BUTTON_HEIGHT,
        dialog,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TABLE_CLOSE)),
        instance,
        nullptr
    );

    // Використовуємо шрифт діалогового вікна для обох кнопок.
    HFONT dialogFont = reinterpret_cast<HFONT>(
        SendMessageW(dialog, WM_GETFONT, 0, 0)
    );

    if (dialogFont)
    {
        SendMessageW(
            deleteButton,
            WM_SETFONT,
            reinterpret_cast<WPARAM>(dialogFont),
            TRUE
        );

        SendMessageW(
            closeButton,
            WM_SETFONT,
            reinterpret_cast<WPARAM>(dialogFont),
            TRUE
        );
    }

    Layout();
}


void ObjectTable::Layout()
{
    if (!dialog)
        return;

    RECT client = {};
    GetClientRect(dialog, &client);

    const int width = client.right - client.left;
    const int height = client.bottom - client.top;

    const int buttonY = height - BUTTON_HEIGHT - BUTTON_MARGIN;

    if (listView)
    {
        MoveWindow(
            listView,
            8, 8,
            width - 16,
            height - 52,
            TRUE
        );
    }

    if (deleteButton)
    {
        MoveWindow(
            deleteButton,
            BUTTON_MARGIN,
            buttonY,
            DELETE_BUTTON_WIDTH,
            BUTTON_HEIGHT,
            TRUE
        );
    }

    if (closeButton)
    {
        MoveWindow(
            closeButton,
            width - CLOSE_BUTTON_WIDTH - BUTTON_MARGIN,
            buttonY,
            CLOSE_BUTTON_WIDTH,
            BUTTON_HEIGHT,
            TRUE
        );
    }
}


INT_PTR CALLBACK ObjectTable::DialogProc(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    ObjectTable* self = reinterpret_cast<ObjectTable*>(
        GetWindowLongPtrW(window, DWLP_USER)
    );

    if (message == WM_INITDIALOG)
    {
        self = reinterpret_cast<ObjectTable*>(lParam);

        if (!self)
            return FALSE;

        SetWindowLongPtrW(
            window,
            DWLP_USER,
            reinterpret_cast<LONG_PTR>(self)
        );

        self->dialog = window;
        self->OnInitDialog();

        return TRUE;
    }

    if (!self)
        return FALSE;

    switch (message)
    {
        case WM_SIZE:
            self->Layout();
            return TRUE;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case ID_TABLE_DELETE:
                {
                    if (self->listView)
                    {
                        int selected = static_cast<int>(
                            SendMessageW(
                                self->listView,
                                LVM_GETNEXTITEM,
                                static_cast<WPARAM>(-1),
                                LVNI_SELECTED
                            )
                        );

                        if (selected >= 0)
                        {
                            self->Notify(
                                TABLE_DELETE_REQUESTED,
                                selected
                            );
                        }
                    }

                    return TRUE;
                }

                case ID_TABLE_CLOSE:
                    self->Hide();
                    return TRUE;
            }

            break;

        case WM_NOTIFY:
        {
            NMHDR* header = reinterpret_cast<NMHDR*>(lParam);

            if (header &&
                header->hwndFrom == self->listView &&
                header->code == LVN_ITEMCHANGED)
            {
                NMLISTVIEW* change =
                    reinterpret_cast<NMLISTVIEW*>(lParam);

                if ((change->uNewState & LVIS_SELECTED) &&
                    !(change->uOldState & LVIS_SELECTED))
                {
                    self->Notify(
                        TABLE_ROW_SELECTED,
                        change->iItem
                    );
                }
            }

            return TRUE;
        }

        case WM_CLOSE:
            self->Hide();
            return TRUE;

        case WM_NCDESTROY:
            SetWindowLongPtrW(window, DWLP_USER, 0);

            self->dialog = nullptr;
            self->listView = nullptr;
            self->deleteButton = nullptr;
            self->closeButton = nullptr;

            return TRUE;
    }

    return FALSE;
}

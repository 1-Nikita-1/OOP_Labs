#pragma once

#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif

#include <windows.h>
#include <commctrl.h>

#include "Shape.h"
#include "ObjectTable.h"

class MyEditor
{
private:
    static constexpr int MAX_SHAPES = 125;

    // Єдиний екземпляр Singleton.
    static MyEditor* instance;

    HWND hwnd = nullptr;
    HWND toolbar = nullptr;

    HINSTANCE hInstance = nullptr;
    HMENU mainMenu = nullptr;
    HIMAGELIST imageList = nullptr;

    Shape* pcshape[MAX_SHAPES] = {};
    int shapeCount = 0;
    int selectedShape = -1;

    ShapeType currentShape = TYPE_POINT;

    bool isDrawing = false;
    POINT startPoint = {};
    POINT currentPoint = {};

    ObjectTable objectTable;

    MyEditor() = default;
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    // Створення інтерфейсу
    HMENU CreateApplicationMenu();
    HIMAGELIST CreateToolbarImages();
    bool CreateToolbar();

    // Робота з об'єктами
    void AddShape(Shape* shape);
    void DeleteShape(int index);
    void ClearShapes();
    void UpdateTable();
    void UpdateTitle();
    void Cleanup();

    bool SaveObjectsToFile();
    bool LoadObjectsFromFile();

    // Callback від незалежного модуля таблиці
    static void TableEventCallback(
        void* context,
        ObjectTableEvent event,
        int rowIndex
    );

    void HandleTableEvent(ObjectTableEvent event, int rowIndex);

    // Обробники повідомлень
    LRESULT OnCreate();
    LRESULT OnCommand(WPARAM wParam);
    LRESULT OnNotify(LPARAM lParam);

    LRESULT OnLButtonDown(LPARAM lParam);
    LRESULT OnMouseMove(LPARAM lParam);
    LRESULT OnLButtonUp(LPARAM lParam);
    LRESULT OnPaint();

    LRESULT HandleMessage(
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    // Статичний callback Windows
    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

public:
    ~MyEditor();

    static MyEditor* GetInstance();
    static void DestroyInstance();

    int Run(HINSTANCE instance, int nCmdShow);
};

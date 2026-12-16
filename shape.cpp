#include "Shape.h"

#include <new>


// Допоміжна функція для нормалізації координат
static void NormalizeBounds(
    int x1, int y1,
    int x2, int y2,
    int& left, int& top,
    int& right, int& bottom)
{
    left = (x1 < x2) ? x1 : x2;
    top = (y1 < y2) ? y1 : y2;

    right = (x1 > x2) ? x1 : x2;
    bottom = (y1 > y2) ? y1 : y2;
}


// Допоміжна функція для визначення радіусів еліпса
static void GetEllipseBounds(
    POINT center,
    POINT corner,
    int& left, int& top,
    int& right, int& bottom)
{
    int radiusX = (corner.x >= center.x)
        ? corner.x - center.x
        : center.x - corner.x;

    int radiusY = (corner.y >= center.y)
        ? corner.y - center.y
        : center.y - corner.y;

    left = center.x - radiusX;
    right = center.x + radiusX;

    top = center.y - radiusY;
    bottom = center.y + radiusY;
}


// ==============================
// PointShape
// ==============================

PointShape::PointShape(int px, int py)
{
    x = px;
    y = py;
}

void PointShape::Show(HDC hdc) const
{
    SetPixelV(hdc, x, y, RGB(0, 0, 0));
}


// ==============================
// LineShape
// ==============================

LineShape::LineShape(int px1, int py1, int px2, int py2)
{
    x1 = px1;
    y1 = py1;
    x2 = px2;
    y2 = py2;
}

void LineShape::Show(HDC hdc) const
{
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));

    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);

    MoveToEx(hdc, x1, y1, nullptr);
    LineTo(hdc, x2, y2);

    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}


// ==============================
// RectShape
// ==============================

RectShape::RectShape(int px1, int py1, int px2, int py2)
{
    x1 = px1;
    y1 = py1;
    x2 = px2;
    y2 = py2;
}

void RectShape::Show(HDC hdc) const
{
    int left, top, right, bottom;

    NormalizeBounds(
        x1, y1, x2, y2,
        left, top, right, bottom
    );

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));

    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(
        hdc,
        GetStockObject(NULL_BRUSH)
    );

    Rectangle(hdc, left, top, right, bottom);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);
}


// ==============================
// EllipseShape
// ==============================

EllipseShape::EllipseShape(int cx, int cy, int ex, int ey)
{
    centerX = cx;
    centerY = cy;

    cornerX = ex;
    cornerY = ey;
}

void EllipseShape::Show(HDC hdc) const
{
    int left, top, right, bottom;

    GetEllipseBounds(
        { centerX, centerY },
        { cornerX, cornerY },
        left, top, right, bottom
    );

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HBRUSH brush = CreateSolidBrush(RGB(128, 128, 128));

    if (!pen || !brush)
    {
        if (pen)
            DeleteObject(pen);

        if (brush)
            DeleteObject(brush);

        return;
    }

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);

    Ellipse(hdc, left, top, right, bottom);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);
    DeleteObject(brush);
}


// ==============================
// Створення геометричних фігур
// ==============================

Shape* CreateShape(ShapeType type, POINT start, POINT end)
{
    switch (type)
    {
        case TYPE_POINT:
            return new (std::nothrow) PointShape(
                start.x, start.y
            );

        case TYPE_LINE:
            return new (std::nothrow) LineShape(
                start.x, start.y,
                end.x, end.y
            );

        case TYPE_RECT:
            return new (std::nothrow) RectShape(
                start.x, start.y,
                end.x, end.y
            );

        case TYPE_ELLIPSE:
            return new (std::nothrow) EllipseShape(
                start.x, start.y,
                end.x, end.y
            );
    }

    return nullptr;
}


// ==============================
// Попереднє відображення фігур
// ==============================

void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current)
{
    // Суцільний чорний гумовий слід
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));

    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(
        hdc,
        GetStockObject(NULL_BRUSH)
    );

    int left, top, right, bottom;

    switch (type)
    {
        case TYPE_POINT:
        {
            SetPixelV(
                hdc,
                current.x,
                current.y,
                RGB(0, 0, 0)
            );

            break;
        }

        case TYPE_LINE:
        {
            MoveToEx(hdc, start.x, start.y, nullptr);
            LineTo(hdc, current.x, current.y);

            break;
        }

        case TYPE_RECT:
        {
            NormalizeBounds(
                start.x, start.y,
                current.x, current.y,
                left, top, right, bottom
            );

            Rectangle(hdc, left, top, right, bottom);

            break;
        }

        case TYPE_ELLIPSE:
        {
            GetEllipseBounds(
                start,
                current,
                left, top, right, bottom
            );

            Ellipse(hdc, left, top, right, bottom);

            break;
        }
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);
}
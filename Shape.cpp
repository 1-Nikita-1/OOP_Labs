#include "Shape.h"

#include <cstdlib>
#include <cmath>
#include <new>


// ==============================
// Налаштування нових фігур
// ==============================

constexpr int CIRCLE_RADIUS = 3;
constexpr int CIRCLE_SPACING = 25;


// ==============================
// Допоміжні функції
// ==============================

static void NormalizeBounds(
    int x1, int y1, int x2, int y2,
    int& left, int& top, int& right, int& bottom)
{
    left = (x1 < x2) ? x1 : x2;
    top = (y1 < y2) ? y1 : y2;
    right = (x1 > x2) ? x1 : x2;
    bottom = (y1 > y2) ? y1 : y2;
}


static void GetRectBounds(
    POINT center, POINT corner,
    int& left, int& top, int& right, int& bottom)
{
    long long dx = static_cast<long long>(corner.x) - center.x;
    long long dy = static_cast<long long>(corner.y) - center.y;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    left = static_cast<int>(center.x - dx);
    right = static_cast<int>(center.x + dx);
    top = static_cast<int>(center.y - dy);
    bottom = static_cast<int>(center.y + dy);
}


// Розрахунок розмірів куба
static int CubeLeft(POINT a, POINT b)
{
    return static_cast<int>(a.x < b.x ? a.x : b.x);
}


static int CubeTop(POINT a, POINT b)
{
    return static_cast<int>(a.y < b.y ? a.y : b.y);
}


static int CubeSide(POINT a, POINT b)
{
    long long width = static_cast<long long>(a.x) - b.x;
    long long height = static_cast<long long>(a.y) - b.y;

    if (width < 0) width = -width;
    if (height < 0) height = -height;

    long long side = width < height ? width : height;

    return static_cast<int>(side < 24 ? 24 : side);
}


static int CubeDepth(POINT a, POINT b)
{
    int depth = CubeSide(a, b) / 4;
    return depth < 8 ? 8 : depth;
}


// ==============================
// Рівномірне розташування кружечків
// ==============================

template<typename DrawDot>
static void ForEachLineDot(
    int x1, int y1,
    int x2, int y2,
    DrawDot drawDot)
{
    double dx = static_cast<double>(x2) - x1;
    double dy = static_cast<double>(y2) - y1;

    double length = std::hypot(dx, dy);

    if (length < CIRCLE_SPACING)
        return;

    // Кружечки розташовуються через однакові проміжки
    for (double distance = CIRCLE_SPACING;
         distance < length;
         distance += CIRCLE_SPACING)
    {
        double t = distance / length;

        int cx = static_cast<int>(
            std::lround(x1 + dx * t)
        );

        int cy = static_cast<int>(
            std::lround(y1 + dy * t)
        );

        drawDot(cx, cy);
    }
}


// ==============================
// Функції малювання
// ==============================

static void DrawLine(
    HDC hdc,
    int x1, int y1,
    int x2, int y2,
    COLORREF color,
    int style,
    int penWidth = 1)
{
    HPEN pen = CreatePen(style, penWidth, color);

    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);

    MoveToEx(hdc, x1, y1, nullptr);
    LineTo(hdc, x2, y2);

    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}


static void DrawRectangle(
    HDC hdc,
    int left, int top,
    int right, int bottom,
    COLORREF color,
    int style,
    bool filled,
    int penWidth = 1)
{
    HPEN pen = CreatePen(style, penWidth, color);

    if (!pen)
        return;

    HBRUSH brush = filled
        ? CreateSolidBrush(RGB(255, 255, 255))
        : (HBRUSH)GetStockObject(NULL_BRUSH);

    if (!brush)
    {
        DeleteObject(pen);
        return;
    }

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);

    Rectangle(hdc, left, top, right, bottom);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    if (filled)
        DeleteObject(brush);

    DeleteObject(pen);
}


static void DrawEllipse(
    HDC hdc,
    int left, int top,
    int right, int bottom,
    COLORREF color,
    int style,
    bool filled = false,
    COLORREF fillColor = RGB(255, 255, 255),
    int penWidth = 1)
{
    HPEN pen = CreatePen(style, penWidth, color);

    if (!pen)
        return;

    HBRUSH brush = filled
        ? CreateSolidBrush(fillColor)
        : (HBRUSH)GetStockObject(NULL_BRUSH);

    if (!brush)
    {
        DeleteObject(pen);
        return;
    }

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);

    Ellipse(hdc, left, top, right, bottom);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    if (filled)
        DeleteObject(brush);

    DeleteObject(pen);
}


// ==============================
// PointShape
// ==============================

PointShape::PointShape(int px, int py)
    : x(px), y(py)
{
}

void PointShape::Show(HDC hdc, bool selected) const
{
    if (selected)
    {
        const COLORREF color = RGB(0, 120, 215);
        DrawEllipse(hdc, x - 5, y - 5, x + 5, y + 5,
            color, PS_SOLID, true, color, 2);
    }
    else
    {
        SetPixelV(hdc, x, y, RGB(0, 0, 0));
    }
}


// ==============================
// LineShape
// ==============================

LineShape::LineShape(int px1, int py1, int px2, int py2)
    : x1(px1), y1(py1), x2(px2), y2(py2)
{
}

void LineShape::Show(HDC hdc, bool selected) const
{
    DrawLine(
        hdc,
        x1, y1, x2, y2,
        selected ? RGB(0, 120, 215) : RGB(0, 0, 0),
        PS_SOLID,
        selected ? 2 : 1
    );
}


// ==============================
// RectShape
// ==============================

RectShape::RectShape(
    int cx, int cy,
    int ex, int ey,
    bool fill)
    : centerX(cx), centerY(cy),
      cornerX(ex), cornerY(ey),
      filled(fill)
{
}

void RectShape::Show(HDC hdc, bool selected) const
{
    int left, top, right, bottom;

    GetRectBounds(
        { centerX, centerY },
        { cornerX, cornerY },
        left, top, right, bottom
    );

    DrawRectangle(
        hdc,
        left, top, right, bottom,
        selected ? RGB(0, 120, 215) : RGB(0, 0, 0),
        PS_SOLID,
        filled,
        selected ? 2 : 1
    );
}


// ==============================
// EllipseShape
// ==============================

EllipseShape::EllipseShape(
    int px1, int py1,
    int px2, int py2,
    bool fill,
    COLORREF color)
    : x1(px1), y1(py1),
      x2(px2), y2(py2),
      filled(fill),
      fillColor(color)
{
}

void EllipseShape::Show(HDC hdc, bool selected) const
{
    int left, top, right, bottom;

    NormalizeBounds(
        x1, y1, x2, y2,
        left, top, right, bottom
    );

    DrawEllipse(
        hdc,
        left, top, right, bottom,
        selected ? RGB(0, 120, 215) : RGB(0, 0, 0),
        PS_SOLID,
        filled,
        fillColor,
        selected ? 2 : 1
    );
}


// ==============================
// LineWithCircles
// Множинне успадкування
// ==============================

LineWithCircles::LineWithCircles(POINT start, POINT end)
    : LineShape(start.x, start.y, end.x, end.y),
      EllipseShape(0, 0, 0, 0)
{
}

void LineWithCircles::Show(HDC hdc, bool selected) const
{
    // Основна лінія
    LineShape::Show(hdc, selected);

    // Чорні заповнені кружечки з однаковим кроком
    ForEachLineDot(
        LineShape::x1,
        LineShape::y1,
        LineShape::x2,
        LineShape::y2,

        [&](int cx, int cy)
        {
            EllipseShape dot(
                cx - CIRCLE_RADIUS,
                cy - CIRCLE_RADIUS,
                cx + CIRCLE_RADIUS,
                cy + CIRCLE_RADIUS,
                true,
                selected ? RGB(0, 120, 215) : RGB(0, 0, 0)
            );

            dot.Show(hdc, selected);
        }
    );
}


// ==============================
// CubeShape
// Множинне успадкування
// ==============================

CubeShape::CubeShape(POINT first, POINT second)
    : RectShape(
        CubeLeft(first, second) + CubeSide(first, second) / 2,
        CubeTop(first, second) + CubeSide(first, second) / 2,
        CubeLeft(first, second) + CubeSide(first, second),
        CubeTop(first, second) + CubeSide(first, second),
        false
    ),
    LineShape(
        CubeLeft(first, second) + CubeSide(first, second),
        CubeTop(first, second),
        CubeLeft(first, second) + CubeSide(first, second)
            + CubeDepth(first, second),
        CubeTop(first, second) - CubeDepth(first, second)
    ),
    left(CubeLeft(first, second)),
    top(CubeTop(first, second)),
    right(CubeLeft(first, second) + CubeSide(first, second)),
    bottom(CubeTop(first, second) + CubeSide(first, second)),
    depth(CubeDepth(first, second)),
    originalFirst(first),
    originalSecond(second)
{
}

void CubeShape::Show(HDC hdc, bool selected) const
{
    // Задня грань
    RectShape back(
        left + depth + (right - left) / 2,
        top - depth + (bottom - top) / 2,
        right + depth,
        bottom - depth,
        false
    );

    back.Show(hdc, selected);

    // З'єднувальні ребра
    LineShape upperLeft(
        left, top,
        left + depth, top - depth
    );

    upperLeft.Show(hdc, selected);

    LineShape::Show(hdc, selected);

    LineShape lowerLeft(
        left, bottom,
        left + depth, bottom - depth
    );

    lowerLeft.Show(hdc, selected);

    LineShape lowerRight(
        right, bottom,
        right + depth, bottom - depth
    );

    lowerRight.Show(hdc, selected);

    // Передня грань
    RectShape::Show(hdc, selected);
}


// ==============================
// Створення геометричних об'єктів
// ==============================

Shape* CreateShape(
    ShapeType type,
    POINT start,
    POINT end)
{
    switch (type)
    {
        case TYPE_POINT:
            return new (std::nothrow) PointShape(
                start.x, start.y
            );

        case TYPE_LINE:
            return new (std::nothrow) LineShape(
                start.x, start.y, end.x, end.y
            );

        case TYPE_RECT:
            return new (std::nothrow) RectShape(
                start.x, start.y, end.x, end.y
            );

        case TYPE_ELLIPSE:
            return new (std::nothrow) EllipseShape(
                start.x, start.y, end.x, end.y
            );

        case TYPE_LINE_CIRCLES:
            return new (std::nothrow) LineWithCircles(
                start, end
            );

        case TYPE_CUBE:
            return new (std::nothrow) CubeShape(
                start, end
            );
    }

    return nullptr;
}


// ==============================
// Попереднє відображення
// Пунктирний червоний слід
// ==============================

void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current)
{
    const COLORREF color = RGB(255, 0, 0);

    int left, top, right, bottom;

    switch (type)
    {
        case TYPE_POINT:
            SetPixelV(hdc, start.x, start.y, color);
            break;

        case TYPE_LINE:
            DrawLine(
                hdc,
                start.x, start.y,
                current.x, current.y,
                color, PS_DASH
            );
            break;

        case TYPE_RECT:
            GetRectBounds(
                start, current,
                left, top, right, bottom
            );

            DrawRectangle(
                hdc,
                left, top, right, bottom,
                color, PS_DASH, false
            );
            break;

        case TYPE_ELLIPSE:
            NormalizeBounds(
                start.x, start.y,
                current.x, current.y,
                left, top, right, bottom
            );

            DrawEllipse(
                hdc,
                left, top, right, bottom,
                color, PS_DASH
            );
            break;

        case TYPE_LINE_CIRCLES:
        {
            DrawLine(
                hdc,
                start.x, start.y,
                current.x, current.y,
                color, PS_DASH
            );

            ForEachLineDot(
                start.x, start.y,
                current.x, current.y,

                [&](int cx, int cy)
                {
                    DrawEllipse(
                        hdc,
                        cx - CIRCLE_RADIUS,
                        cy - CIRCLE_RADIUS,
                        cx + CIRCLE_RADIUS,
                        cy + CIRCLE_RADIUS,
                        color,
                        PS_DASH
                    );
                }
            );

            break;
        }

        case TYPE_CUBE:
        {
            int side = CubeSide(start, current);
            int depth = CubeDepth(start, current);

            left = CubeLeft(start, current);
            top = CubeTop(start, current);
            right = left + side;
            bottom = top + side;

            // Задня грань
            DrawRectangle(
                hdc,
                left + depth, top - depth,
                right + depth, bottom - depth,
                color, PS_DASH, false
            );

            // З'єднувальні ребра
            DrawLine(hdc, left, top,
                left + depth, top - depth, color, PS_DASH);

            DrawLine(hdc, right, top,
                right + depth, top - depth, color, PS_DASH);

            DrawLine(hdc, left, bottom,
                left + depth, bottom - depth, color, PS_DASH);

            DrawLine(hdc, right, bottom,
                right + depth, bottom - depth, color, PS_DASH);

            // Передня грань
            DrawRectangle(
                hdc,
                left, top, right, bottom,
                color, PS_DASH, false
            );

            break;
        }
    }
}
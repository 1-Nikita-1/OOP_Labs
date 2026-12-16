#pragma once

#include <windows.h>

// Типи геометричних фігур
enum ShapeType
{
    TYPE_POINT,
    TYPE_LINE,
    TYPE_RECT,
    TYPE_ELLIPSE
};


// Абстрактний базовий клас
class Shape
{
public:
    virtual ~Shape() = default;

    virtual void Show(HDC hdc) const = 0;
};


// Клас точки
class PointShape : public Shape
{
private:
    int x, y;

public:
    PointShape(int px, int py);
    void Show(HDC hdc) const override;
};


// Клас лінії
class LineShape : public Shape
{
private:
    int x1, y1, x2, y2;

public:
    LineShape(int px1, int py1, int px2, int py2);
    void Show(HDC hdc) const override;
};


// Клас прямокутника
class RectShape : public Shape
{
private:
    int x1, y1, x2, y2;

public:
    RectShape(int px1, int py1, int px2, int py2);
    void Show(HDC hdc) const override;
};


// Клас еліпса
class EllipseShape : public Shape
{
private:
    int centerX, centerY;
    int cornerX, cornerY;

public:
    EllipseShape(int cx, int cy, int ex, int ey);
    void Show(HDC hdc) const override;
};


// Створення геометричної фігури
Shape* CreateShape(ShapeType type, POINT start, POINT end);

// Попереднє відображення фігури під час малювання
void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current
);
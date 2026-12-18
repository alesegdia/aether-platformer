#pragma once

// Vec2 and Rect from com.alesegdia.troidgen.util, with the same float arithmetic.
//
// The definitions live in Geometry.cpp on purpose: the library is compiled without FMA
// contraction (see CMakeLists.txt), and an inline definition would instead be compiled with the
// flags of whichever target includes this header.

namespace troidgen {

/// 2D vector in room-block units (y-up).
struct Vec2
{
    Vec2() = default;
    Vec2(float x_, float y_);

    void Set(float x_, float y_);
    void Set(const Vec2& other);

    Vec2 Add(const Vec2& other) const;
    Vec2 Sub(const Vec2& other) const;

    /// Euclidean distance, computed in double like the original (Math.pow / Math.sqrt).
    float Distance(const Vec2& other) const;

    /// Length: float sum of squares, square root in double, rounded to float.
    float Mod() const;

    /// Normalizes with the original's quirk: y is divided by the length of the vector *after* x
    /// was already divided, so the result is not unit length in general.
    void Nor();

    void Scale(float factor);

    bool operator==(const Vec2& other) const;
    bool operator!=(const Vec2& other) const;

    float x = 0.f;
    float y = 0.f;
};

/// Axis-aligned rectangle. position is the bottom-left corner (y-up), size is width/height.
class Rect
{
public:
    Rect() = default;
    Rect(float x, float y, float width, float height);

    float X1() const;
    float Y1() const;
    float X2() const;
    float Y2() const;

    /// Strict overlap: rectangles that only share an edge do not collide.
    bool CollideWith(const Rect& other) const;

    /// True when the rectangles share part of an edge, and also when they overlap. Touching only
    /// at a corner does not count.
    bool IsTouching(const Rect& other) const;

    Vec2 position;
    Vec2 size;
};

}

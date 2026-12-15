#pragma once

#include "Vector2D.hpp"

class Box {
  public:
    Box() = default;
    Box(double x, double y);
    Box(double x, double y, double w, double h);

    bool     empty();

    Vector2D pos() const;
    Vector2D size() const;

    double   m_x = 0.0;
    double   m_y = 0.0;
    double   m_w = 0.0;
    double   m_h = 0.0;
};
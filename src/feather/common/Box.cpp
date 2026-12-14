#include "Box.hpp"

Box::Box(double x, double y, double w, double h) {
    m_x = x;
    m_y = y;
    m_w = w;
    m_h = h;
}

Box::Box(double x, double y) {
    m_x = x;
    m_y = y;
    
    // m_w and m_h stays 0.0
}

bool Box::empty() {
    return m_w <= 0 || m_h <= 0;
}

Vector2D Box::pos() const {
    return Vector2D(m_x, m_y);
}

Vector2D Box::size() const {
    return Vector2D(m_w, m_h);
}
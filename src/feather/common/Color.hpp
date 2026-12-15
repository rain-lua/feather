#pragma once

class Color {
  public:
    Color() = default;
    Color(float r, float g, float b, float a = 1.0f);

    float m_r = 0.0f;
    float m_g = 0.0f;
    float m_b = 0.0f;
    float m_a = 1.0f;
};
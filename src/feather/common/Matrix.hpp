#pragma once

#include <array>

#include "Box.hpp"
#include "Vector2D.hpp"

#include "../../include/Defines.hpp"

class Matrix {
  public:
    Matrix() = default;
    Matrix(std::array<float, 9> matrix);

    static Matrix identity();
    static Matrix matrixProjection(const Vector2D& size);

    Matrix        projectBox(const Box& box);

    Matrix&       transform(wl_output_transform transform);
    Matrix&       transpose();

    Matrix&       translate(const Vector2D& offset);
    Matrix&       scale(const Vector2D& factors);
    Matrix&       multiply(const Matrix& other);

    Matrix        copy() const {
        return *this;
    }

    const float* data() const;

  private:
    std::array<float, 9> m_matrix{};
};
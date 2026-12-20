#include "Matrix.hpp"

#include "../../include/Defines.hpp"

static const float transforms[][9] = {[WL_OUTPUT_TRANSFORM_NORMAL] =
                                          {
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_90] =
                                          {
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              -1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_180] =
                                          {
                                              -1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              -1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_270] =
                                          {
                                              0.0f,
                                              -1.0f,
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_FLIPPED] =
                                          {
                                              -1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_FLIPPED_90] =
                                          {
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_FLIPPED_180] =
                                          {
                                              1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              -1.0f,
                                              0.0f,
                                              0.0f,
                                              0.0f,
                                              1.0f,
                                          },

                                      [WL_OUTPUT_TRANSFORM_FLIPPED_270] = {
                                          0.0f,
                                          -1.0f,
                                          0.0f,
                                          -1.0f,
                                          0.0f,
                                          0.0f,
                                          0.0f,
                                          0.0f,
                                          1.0f,
                                      }};

// ^ todo: stop clang-format from doing this awful formatting

Matrix::Matrix(std::array<float, 9> matrix) : m_matrix(matrix) {}

Matrix Matrix::identity() {
    return Matrix({1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f});
}

Matrix Matrix::matrixProjection(const Vector2D& size) {
    // https://gitlab.freedesktop.org/wlroots/wlroots/-/merge_requests/5531

    Matrix mat;

    float  x        = 2.0f / size.m_x;
    float  y        = 2.0f / size.m_y;

    // scale
    mat.m_matrix[0] = x;
    mat.m_matrix[4] = y;

    // translation
    mat.m_matrix[2] = -1.0f;
    mat.m_matrix[5] = -1.0f;

    // identity
    mat.m_matrix[8] = 1.0f;

    return mat;
}

Matrix Matrix::projectBox(const Box& box) {
    Matrix mat = Matrix::identity();

    mat.translate(box.pos());
    mat.scale(box.size());

    return copy().multiply(mat);
}

Matrix& Matrix::translate(const Vector2D& offset) {
    return multiply(Matrix(std::array<float, 9>{1.f, 0.f, static_cast<float>(offset.m_x), 0.f, 1.f, static_cast<float>(offset.m_y), 0.f, 0.f, 1.f}));
}

Matrix& Matrix::scale(const Vector2D& factors) {
    return multiply(Matrix(std::array<float, 9>{static_cast<float>(factors.m_x), 0.f, 0.f, 0.f, static_cast<float>(factors.m_y), 0.f, 0.f, 0.f, 1.f}));
}

Matrix& Matrix::multiply(const Matrix& other) {
    const auto&                a      = m_matrix;
    const auto&                b      = other.m_matrix;

    const std::array<float, 9> result = {
        a[0] * b[0] + a[1] * b[3] + a[2] * b[6], a[0] * b[1] + a[1] * b[4] + a[2] * b[7], a[0] * b[2] + a[1] * b[5] + a[2] * b[8],
        a[3] * b[0] + a[4] * b[3] + a[5] * b[6], a[3] * b[1] + a[4] * b[4] + a[5] * b[7], a[3] * b[2] + a[4] * b[5] + a[5] * b[8],
        a[6] * b[0] + a[7] * b[3] + a[8] * b[6], a[6] * b[1] + a[7] * b[4] + a[8] * b[7], a[6] * b[2] + a[7] * b[5] + a[8] * b[8]};

    m_matrix = result;

    return *this;
}

Matrix& Matrix::transform(wl_output_transform transform) {
    return multiply(Matrix(std::array<float, 9>{transforms[transform][0], transforms[transform][1], transforms[transform][2], transforms[transform][3],
                                                transforms[transform][4], transforms[transform][5], transforms[transform][6], transforms[transform][7],
                                                transforms[transform][8]}));
}

Matrix& Matrix::transpose() {
    std::swap(m_matrix[1], m_matrix[3]);
    std::swap(m_matrix[2], m_matrix[6]);
    std::swap(m_matrix[5], m_matrix[7]);

    return *this;
}

const float* Matrix::data() const {
    return m_matrix.data();
}
#pragma once

#include <GLES2/gl2.h>

#include "../../../common/Matrix.hpp"

class Shader {
  public:
    GLuint m_program = 0;

    GLint  proj      = -1;
    GLint  color     = -1;
    GLint  tex       = -1;
    GLint  alpha     = -1;
    GLint  posAttrib = -1;
    GLint  texAttrib = -1;

    void   create(const char* vertexSrc, const char* fragmentSrc);
    void   destroy();

    void   use();
    void   unuse();

    void   setUniform(int location, int value);
    void   setUniform(int location, float value);
    void   setUniform(int location, const Matrix& matrix);

    GLint  getUniformLocation(const char* name);
    GLint  getAttribLocation(const char* name);

    bool   valid() {
        return m_program != 0;
    }
};
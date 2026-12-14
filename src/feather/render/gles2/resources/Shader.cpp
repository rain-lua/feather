#include "Shader.hpp"

#include "../../../Feather.hpp"

void Shader::create(const char* vertexSrc, const char* fragmentSrc) {
    m_program = g_Feather->m_GLES2->createProgram(vertexSrc, fragmentSrc);
}

void Shader::destroy() {
    glDeleteProgram(m_program);

    m_program = 0;
}

void Shader::use() {
    glUseProgram(m_program);
}

void Shader::unuse() {
    glUseProgram(0);
}

void Shader::setUniform(int location, int value) {
    glUniform1i(location, value);
}

void Shader::setUniform(int location, float value) {
    glUniform1f(location, value);
}

void Shader::setUniform(int location, const Matrix& matrix) {
    glUniformMatrix3fv(location, 1, GL_FALSE, matrix.data());
}

GLint Shader::getUniformLocation(const char* name) {
    return glGetUniformLocation(m_program, name);
}

GLint Shader::getAttribLocation(const char* name) {
    return glGetAttribLocation(m_program, name);
}

#pragma once

#include <GLES2/gl2.h>

#include "../../../common/Vector2D.hpp"

#include "../../../../include/Includes.hpp"

class Texture {
  public:
    Texture() = default;
    Texture(wlr_texture* tex);

    bool create();
    void destroy();

    void bind();
    void unbind();

    void setParameter(GLenum parameter, GLint value);

    bool valid() {
        return m_id != 0;
    }

    GLuint id() {
        return m_id;
    }

    GLenum target() {
        return m_target;
    }

    bool hasAlpha() {
        return m_hasAlpha;
    }

    int width() {
        return m_size.m_x;
    }

    int height() {
        return m_size.m_y;
    }

  private:
    GLuint   m_id     = 0;
    GLenum   m_target = GL_TEXTURE_2D;

    Vector2D m_size;
    bool     m_hasAlpha;
};
#pragma once

#include <GLES2/gl2.h>

#include "Texture.hpp"

#include "../../../common/Vector2D.hpp"

class Framebuffer {
  public:
    ~Framebuffer();

    bool create(int w, int h);
    void destroy();

    void bind();

    bool valid() {
        return m_fbo != 0;
    }

    GLuint id() {
        return m_fbo;
    }

    Vector2D size() {
        return m_size;
    }

  private:
    GLuint   m_fbo = 0;
    Vector2D m_size;

    friend class Renderbuffer;
};
#pragma once

#include "Framebuffer.hpp"

#include "../../../listener/Listener.hpp"

class Renderbuffer {
  public:
    ~Renderbuffer();

    bool         create(wlr_buffer* buffer);
    void         destroy();

    void         bind();
    void         fbrb();

    Framebuffer* fb() {
        return &m_framebuffer;
    }

    wlr_buffer* buf() {
        return m_buffer;
    }

    bool valid() {
        return m_rbo != 0;
    }

  private:
    GLuint      m_rbo = 0;
    Framebuffer m_framebuffer;

    EGLImageKHR m_image  = EGL_NO_IMAGE_KHR;
    wlr_buffer* m_buffer = nullptr;

    Listener    m_destroy;
};
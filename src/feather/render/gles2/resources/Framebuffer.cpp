#include "Framebuffer.hpp"

bool Framebuffer::create(int w, int h) {
    if (w <= 0 || h <= 0) {
        return false;
    }

    if (valid()) {
        return true;
    }

    GLint  previousFBO    = 0;

    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);

    bool success = true;

    if (!valid()) {
        glGenFramebuffers(1, &m_fbo);
    }

    if (!valid()) {
        success = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);

    if (!success) {
        destroy();

        return false;
    }

    m_size = Vector2D(w, h);

    return true;
}

Framebuffer::~Framebuffer() {
    destroy();
}

void Framebuffer::bind() {
    if (!valid()) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
}

void Framebuffer::destroy() {
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
    }

    m_size = Vector2D(0, 0);
    m_fbo  = 0;
}
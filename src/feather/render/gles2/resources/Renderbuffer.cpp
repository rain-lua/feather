#include "Renderbuffer.hpp"

#include "../../../Feather.hpp"
#include "../../../../debug/Logger.hpp"

bool Renderbuffer::create(wlr_buffer* buffer) {
    if (!buffer) {
        return false;
    }

    if (valid()) {
        return true;
    }

    wlr_dmabuf_attributes dmabuf = {0};

    if (!wlr_buffer_get_dmabuf(buffer, &dmabuf)) {
        return false;
    }

    GLint previousRBO = 0;
    GLint previousFBO = 0;

    glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRBO);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);

    bool success = true;

    m_image      = g_Feather->m_FEGL->createImage(&dmabuf);

    if (m_image == EGL_NO_IMAGE_KHR) {
        Logger::log(LogLevel::ERROR, "createImageFromDmaBuf() failed!");

        success = false;
    }

    if (success) {
        glGenRenderbuffers(1, &m_rbo);

        if (!valid()) {
            success = false;
        }
    }

    if (success) {
        this->bind();

        g_Feather->m_GLES2->m_procs.glEGLImageTargetRenderbufferStorageOES(GL_RENDERBUFFER, reinterpret_cast<GLeglImageOES>(m_image));

        success = glGetError() == GL_NO_ERROR;
    }

    glBindRenderbuffer(GL_RENDERBUFFER, previousRBO);

    if (success) {
        m_framebuffer.m_size = Vector2D(buffer->width, buffer->height);

        glGenFramebuffers(1, &m_framebuffer.m_fbo);

        if (!m_framebuffer.valid()) {
            success = false;
        }
    }

    if (success) {
        m_framebuffer.bind();

        this->fbrb();

        const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

        success             = status == GL_FRAMEBUFFER_COMPLETE;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);

    if (!success) {
        destroy();

        return false;
    }

    m_buffer = buffer;

    m_destroy.connect(&buffer->events.destroy, this, [](void* owner, void*) {
        Renderbuffer* rb = static_cast<Renderbuffer*>(owner);

        g_Feather->removeFromVector(g_Feather->m_FRenderer->m_renderbuffers, rb);
    });

    return true;
}

Renderbuffer::~Renderbuffer() {
    destroy();
}

void Renderbuffer::fbrb() {
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_rbo);
}

void Renderbuffer::bind() {
    if (!valid()) {
        return;
    }

    glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
}

void Renderbuffer::destroy() {
    m_framebuffer.destroy();

    if (m_rbo) {
        glDeleteRenderbuffers(1, &m_rbo);
    }

    if (m_image != EGL_NO_IMAGE_KHR) {
        g_Feather->m_FEGL->m_procs.eglDestroyImageKHR(wlr_egl_get_display(g_Feather->m_egl), m_image);

        m_image = EGL_NO_IMAGE_KHR;
    }

    m_rbo    = 0;
    m_buffer = nullptr;
}
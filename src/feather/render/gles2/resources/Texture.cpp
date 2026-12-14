
#include "Texture.hpp"

#include "../../../../debug/Logger.hpp"

Texture::Texture(wlr_texture* tex) {
    if (!tex) {
        return;
    }

    if (!wlr_texture_is_gles2(tex)) {
        Logger::log(LogLevel::ERROR, "wlr_texture is not gles2!");
        return;
    }

    wlr_gles2_texture_attribs attribs{};
    wlr_gles2_texture_get_attribs(tex, &attribs);

    m_id       = attribs.tex;
    m_target   = attribs.target;
    m_hasAlpha = attribs.has_alpha;

    m_size     = Vector2D(tex->width, tex->height);
}

bool Texture::create() {
    if (valid()) {
        return true;
    }

    glGenTextures(1, &m_id);

    return true;
}

void Texture::bind() {
    if (!valid()) {
        return;
    }

    glBindTexture(m_target, m_id);
}

void Texture::unbind() {
    glBindTexture(m_target, 0);
}

void Texture::setParameter(GLenum parameter, GLint value) {
    if (!valid()) {
        return;
    }

    glTexParameteri(m_target, parameter, value);
}

void Texture::destroy() {
    if (valid()) {
        glDeleteTextures(1, &m_id);

        m_id = 0;
    }
}
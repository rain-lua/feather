#include "EGL.hpp"

#include <libdrm/drm_fourcc.h>

#include "../../debug/Logger.hpp"
#include "../Feather.hpp"

#include <cstring>

static void loadEglProc(void* procPtr, const char* name) {
    void* proc = reinterpret_cast<void*>(eglGetProcAddress(name));

    if (!proc) {
        Logger::log(LogLevel::ERROR, "eglGetProcAddress(%s) failed", name);
        std::abort();
    }

    *reinterpret_cast<void**>(procPtr) = proc;
}

bool checkEglExt(const char* exts, const char* ext) {
    const size_t extlen = std::strlen(ext);
    const char*  end    = exts + std::strlen(exts);

    while (exts < end) {
        if (*exts == ' ') {
            ++exts;
            continue;
        }

        const size_t n = std::strcspn(exts, " ");

        if (n == extlen && std::strncmp(ext, exts, n) == 0) {
            return true;
        }

        exts += n;
    }

    return false;
}

FEGL::FEGL() {
    if (!makeCurrent()) {
        Logger::log(LogLevel::ERROR, "Could not make EGL context current!");
        return;
    }

    Logger::log(LogLevel::INFO, "Creating the Feather EGL impl!");

    const char* displayExtsStr = eglQueryString(wlr_egl_get_display(g_Feather->m_egl), EGL_EXTENSIONS);

    if (displayExtsStr == nullptr) {
        Logger::log(LogLevel::ERROR, "Failed to query EGL display extensions!");
        return;
    }

    if (checkEglExt(displayExtsStr, "EGL_KHR_image_base")) {
        m_exts.KHR_image_base = true;
    
        loadEglProc(&m_procs.eglCreateImageKHR, "eglCreateImageKHR");
        loadEglProc(&m_procs.eglDestroyImageKHR, "eglDestroyImageKHR");
    }

    m_exts.EXT_image_dma_buf_import           = checkEglExt(displayExtsStr, "EGL_EXT_image_dma_buf_import");
    m_exts.EXT_image_dma_buf_import_modifiers = checkEglExt(displayExtsStr, "EGL_EXT_image_dma_buf_import_modifiers");
}

bool FEGL::makeCurrent() {
    EGLDisplay display = wlr_egl_get_display(g_Feather->m_egl);
    EGLContext context = wlr_egl_get_context(g_Feather->m_egl);

    if (eglGetCurrentContext() == context && eglGetCurrentDisplay() == display) {
        return true;
    }

    if (eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context) != EGL_TRUE) {
        Logger::log(LogLevel::ERROR, "eglMakeCurrent failed!");

        return false;
    }

    return true;
}

EGLImageKHR FEGL::createImage(wlr_dmabuf_attributes* attributes) {
    EGLDisplay display = wlr_egl_get_display(g_Feather->m_egl);

    if (!m_exts.KHR_image_base || !m_exts.EXT_image_dma_buf_import) {
        return EGL_NO_IMAGE_KHR;
    }

    const bool hasModifiers = m_exts.EXT_image_dma_buf_import_modifiers;

    if (attributes->modifier != DRM_FORMAT_MOD_INVALID && attributes->modifier != DRM_FORMAT_MOD_LINEAR && !hasModifiers) {
        return EGL_NO_IMAGE_KHR;
    }

    if (attributes->width == 0 || attributes->height == 0 || attributes->n_planes <= 0 || attributes->n_planes > WLR_DMABUF_MAX_PLANES) {
        return EGL_NO_IMAGE_KHR;
    }

    struct {
        EGLint fd, offset, pitch, modLo, modHi;
    } planeAttributes[] = {
        {EGL_DMA_BUF_PLANE0_FD_EXT, EGL_DMA_BUF_PLANE0_OFFSET_EXT, EGL_DMA_BUF_PLANE0_PITCH_EXT, EGL_DMA_BUF_PLANE0_MODIFIER_LO_EXT,
         EGL_DMA_BUF_PLANE0_MODIFIER_HI_EXT},
        {EGL_DMA_BUF_PLANE1_FD_EXT, EGL_DMA_BUF_PLANE1_OFFSET_EXT, EGL_DMA_BUF_PLANE1_PITCH_EXT, EGL_DMA_BUF_PLANE1_MODIFIER_LO_EXT,
         EGL_DMA_BUF_PLANE1_MODIFIER_HI_EXT},
        {EGL_DMA_BUF_PLANE2_FD_EXT, EGL_DMA_BUF_PLANE2_OFFSET_EXT, EGL_DMA_BUF_PLANE2_PITCH_EXT, EGL_DMA_BUF_PLANE2_MODIFIER_LO_EXT,
         EGL_DMA_BUF_PLANE2_MODIFIER_HI_EXT},
        {EGL_DMA_BUF_PLANE3_FD_EXT, EGL_DMA_BUF_PLANE3_OFFSET_EXT, EGL_DMA_BUF_PLANE3_PITCH_EXT, EGL_DMA_BUF_PLANE3_MODIFIER_LO_EXT,
         EGL_DMA_BUF_PLANE3_MODIFIER_HI_EXT},
    };

    unsigned int index = 0;

    EGLint       attribs[50];

    attribs[index++] = EGL_WIDTH;
    attribs[index++] = static_cast<EGLint>(attributes->width);
    attribs[index++] = EGL_HEIGHT;
    attribs[index++] = static_cast<EGLint>(attributes->height);
    attribs[index++] = EGL_LINUX_DRM_FOURCC_EXT;
    attribs[index++] = static_cast<EGLint>(attributes->format);

    for (int i = 0; i < attributes->n_planes; ++i) {
        const auto& plane = planeAttributes[i];

        attribs[index++]  = plane.fd;
        attribs[index++]  = attributes->fd[i];
        attribs[index++]  = plane.offset;
        attribs[index++]  = static_cast<EGLint>(attributes->offset[i]);
        attribs[index++]  = plane.pitch;
        attribs[index++]  = static_cast<EGLint>(attributes->stride[i]);

        if (hasModifiers && attributes->modifier != DRM_FORMAT_MOD_INVALID) {
            attribs[index++] = plane.modLo;
            attribs[index++] = static_cast<EGLint>(attributes->modifier & 0xFFFFFFFF);
            attribs[index++] = plane.modHi;
            attribs[index++] = static_cast<EGLint>(attributes->modifier >> 32);
        }
    }

    attribs[index++]  = EGL_IMAGE_PRESERVED_KHR;

    attribs[index++]  = EGL_TRUE;
    attribs[index++]  = EGL_NONE;

    EGLImageKHR image = m_procs.eglCreateImageKHR(display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, nullptr, attribs);

    if (image == EGL_NO_IMAGE_KHR) {
        Logger::log(LogLevel::ERROR, "eglCreateImageKHR failed!");

        return EGL_NO_IMAGE_KHR;
    }

    return image;
}
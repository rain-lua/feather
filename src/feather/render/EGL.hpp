#pragma once

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include "../../include/Defines.hpp"

class FEGL {
  public:
    FEGL();

    bool makeCurrent();

    struct {
        bool KHR_image_base                     = false;
        bool EXT_image_dma_buf_import           = false;
        bool EXT_image_dma_buf_import_modifiers = false;
    } m_exts;

    struct {
        PFNEGLDESTROYIMAGEKHRPROC         eglDestroyImageKHR;
        PFNEGLCREATEIMAGEKHRPROC          eglCreateImageKHR;
    } m_procs;

    EGLImageKHR createImage(wlr_dmabuf_attributes* attributes);
};
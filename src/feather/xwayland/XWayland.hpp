#pragma once

#include "../../include/Defines.hpp"

class XWayland {
  public:
    XWayland();
    ~XWayland();

#ifdef XWAYLAND
    // -------------------------
    wlr_xwayland* m_xwayland = nullptr;
    // -------------------------
#endif

    void setEnv();
    void unsetEnv();
};
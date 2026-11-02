#include "XWayland.hpp"

#include "../../debug/Logger.hpp"
#include "../Feather.hpp"

XWayland::XWayland() {
#ifdef XWAYLAND
    // -------------------------
    m_xwayland = wlr_xwayland_create(g_Feather->m_display, g_Feather->m_compositor, true);

    if (!m_xwayland) {
        Logger::log(LogLevel::ERROR, "Failed to create XWayland server!");
    }
    // -------------------------
#endif
}

XWayland::~XWayland() {
#ifdef XWAYLAND
    // -------------------------
    if (m_xwayland) {
        wlr_xwayland_destroy(m_xwayland);
    }
    // -------------------------
#endif
}

void XWayland::setEnv() {
#ifdef XWAYLAND
    // -------------------------
    if (m_xwayland) {
        setenv("DISPLAY", m_xwayland->display_name, 1);
    }
    // -------------------------
#endif
}

void XWayland::unsetEnv() {
#ifdef XWAYLAND
    // -------------------------
    unsetenv("DISPLAY");
    // -------------------------
#endif
}
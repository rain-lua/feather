#pragma once

#include "../include/Defines.hpp"

#include "../config/ConfigManager.hpp"

#include "layout/LayoutManager.hpp"
#include "managers/InputManager.hpp"

#include "xwayland/XWayland.hpp"

#include "render/EGL.hpp"
#include "render/Renderer.hpp"
#include "render/gles2/GLES2.hpp"

#include "classes/Monitor.hpp"
#include "classes/Window.hpp"

#include "misc/Misc.hpp"

class Feather {
  public:
    Feather();
    ~Feather();

    // ------------------------------------------------

    bool                                  initialize();
    void                                  run();

    void                                  stop();
    void                                  cleanup();

    // -----------------------------------------------

    wl_display*                           m_display;
    wl_event_loop*                        m_eventLoop;

    wlr_backend*                          m_backend;
    wlr_renderer*                         m_renderer;

    wl_event_source*                      m_sigIntSource;
    wl_event_source*                      m_sigTermSource;

    wlr_allocator*                        m_allocator;
    wlr_compositor*                       m_compositor;
    wlr_subcompositor*                    m_subcompositor;
    wlr_data_device_manager*              m_dataDeviceManager;
    wlr_output_layout*                    m_outputLayout;

    wlr_egl*                              m_egl;

    wlr_xdg_shell*                        m_xdgShell;
    wlr_xdg_decoration_manager_v1*        m_xdgDecorationManager;

    wlr_cursor*                           m_cursor;
    wlr_xcursor_manager*                  m_xcursorManager;

    wlr_seat*                             m_seat;

    std::unique_ptr<FEGL>                 m_FEGL;
    std::unique_ptr<GLES2>                m_GLES2;
    std::unique_ptr<FRenderer>            m_FRenderer;
    std::unique_ptr<XWayland>             m_XWayland;

    std::unique_ptr<ConfigManager>        m_ConfigManager;
    std::unique_ptr<InputManager>         m_InputManager;
    std::unique_ptr<LayoutManager>        m_LayoutManager;

    int                                   m_drmFD;

    bool                                  m_cleaningUp;

    Window*                               findWindowAt(double lx, double ly, wlr_surface** surface, double* sx, double* sy);

    void                                  focusWindow(Window* window);
    void                                  closeWindow(Window* window);

    Window*                               m_focusedWindow;

    std::vector<std::unique_ptr<Monitor>> m_outputs;
    std::vector<std::unique_ptr<Window>>  m_windows;

    // -----------------------------------------------

    template <typename T> void            removeFromVector(std::vector<std::unique_ptr<T>>& vector, T* ptr) {
        erasePtr(vector, ptr);
    }

    WLLISTENER(m_newOutput);
    WLLISTENER(m_newWindow);
    WLLISTENER(m_newInput);

    WLLISTENER(m_cursorMotion);
    WLLISTENER(m_cursorMotionAbsolute);
    WLLISTENER(m_cursorButton);
    WLLISTENER(m_cursorAxis);
    WLLISTENER(m_cursorFrame);

    WLLISTENER(m_requestCursor);
    WLLISTENER(m_pointerFocusChange);
    WLLISTENER(m_requestSetSelection);
};

inline std::unique_ptr<Feather> g_Feather;
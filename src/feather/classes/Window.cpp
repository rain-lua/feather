#include "Window.hpp"

#include "../../debug/Logger.hpp"
#include "../Feather.hpp"
#include "../misc/Misc.hpp"

Window::Window(wlr_xdg_toplevel* toplevel) {
    m_toplevel = toplevel;

    m_map.connect(&toplevel->base->surface->events.map, this, &Window::map);
    m_unmap.connect(&toplevel->base->surface->events.unmap, this, &Window::unmap);
    m_commit.connect(&toplevel->base->surface->events.commit, this, &Window::commit);
    m_destroy.connect(&toplevel->events.destroy, this, &Window::destroy);
    m_requestMove.connect(&toplevel->events.request_move, this, &Window::requestMove);
    m_requestResize.connect(&toplevel->events.request_resize, this, &Window::requestResize);
    m_requestMaximize.connect(&toplevel->events.request_maximize, this, &Window::requestMaximize);
    m_requestFullscreen.connect(&toplevel->events.request_fullscreen, this, &Window::requestFullscreen);
}

void Window::map(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);

    Logger::log(LogLevel::DEBUG, "Window map");

    window->m_mapped = true;

    g_Feather->m_LayoutManager->tile();
    g_Feather->focusWindow(window);
}

void Window::unmap(void* owner, void*) {
    Window* window   = static_cast<Window*>(owner);

    window->m_mapped = false;

    Logger::log(LogLevel::DEBUG, "Window unmap");
}

void Window::commit(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);

    if (window->m_toplevel->base->initial_commit) {
        wlr_xdg_toplevel_set_size(window->m_toplevel, 0, 0);
    }
}

void Window::destroy(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);

    window->m_map.disconnect();
    window->m_unmap.disconnect();
    window->m_commit.disconnect();
    window->m_destroy.disconnect();
    window->m_requestMove.disconnect();
    window->m_requestResize.disconnect();
    window->m_requestMaximize.disconnect();
    window->m_requestFullscreen.disconnect();

    g_Feather->removeFromVector(g_Feather->m_windows, window);

    if (!g_Feather->m_windows.empty()) {
        g_Feather->focusWindow(g_Feather->m_windows.front().get());
    } else {
        g_Feather->m_focusedWindow = nullptr;
    }

    g_Feather->m_LayoutManager->tile();
}

void Window::requestMove(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);
}

void Window::requestResize(void* owner, void* data) {
    Window*                        window = static_cast<Window*>(owner);

    wlr_xdg_toplevel_resize_event* event  = static_cast<wlr_xdg_toplevel_resize_event*>(data);
}

void Window::requestMaximize(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);

    if (window->xdgSurface()->initialized) {
        wlr_xdg_surface_schedule_configure(window->xdgSurface());
    }
}

void Window::requestFullscreen(void* owner, void*) {
    Window* window = static_cast<Window*>(owner);

    if (window->xdgSurface()->initialized) {
        wlr_xdg_surface_schedule_configure(window->xdgSurface());
    }
}
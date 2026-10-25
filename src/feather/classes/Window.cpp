#include "Window.hpp"

#include "../../debug/Logger.hpp"
#include "../Feather.hpp"
#include "../misc/Misc.hpp"

void Window::init(wlr_xdg_toplevel* xdgToplevel) {
    m_xdgToplevel           = xdgToplevel;
    m_sceneTree             = wlr_scene_xdg_surface_create(&g_Feather->m_scene->tree, xdgToplevel->base);

    m_sceneTree->node.data  = this;
    xdgToplevel->base->data = m_sceneTree;

    m_map.connect(&xdgToplevel->base->surface->events.map, this, &Window::onMap);
    m_unmap.connect(&xdgToplevel->base->surface->events.unmap, this, &Window::onUnmap);
    m_commit.connect(&xdgToplevel->base->surface->events.commit, this, &Window::onCommit);
    m_destroy.connect(&xdgToplevel->events.destroy, this, &Window::onDestroy);
    m_requestMove.connect(&xdgToplevel->events.request_move, this, &Window::onRequestMove);
    m_requestResize.connect(&xdgToplevel->events.request_resize, this, &Window::onRequestResize);
    m_requestMaximize.connect(&xdgToplevel->events.request_maximize, this, &Window::onRequestMaximize);
    m_requestFullscreen.connect(&xdgToplevel->events.request_fullscreen, this, &Window::onRequestFullscreen);
}

void Window::onMap(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);

    Logger::log(LogLevel::DEBUG, "Window map");

    g_Feather->m_LayoutManager->tile();
    g_Feather->focusWindow(window);
}

void Window::onUnmap(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);

    Logger::log(LogLevel::DEBUG, "Window unmap");
}

void Window::onCommit(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);

    if (window->m_xdgToplevel->base->initial_commit) {
        wlr_xdg_toplevel_set_size(window->m_xdgToplevel, 0, 0);
    }
}

void Window::onDestroy(void* owner, void* data) {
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

void Window::onRequestMove(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);
}

void Window::onRequestResize(void* owner, void* data) {
    Window*                        window = static_cast<Window*>(owner);

    wlr_xdg_toplevel_resize_event* event  = static_cast<wlr_xdg_toplevel_resize_event*>(data);
}

void Window::onRequestMaximize(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);

    if (window->m_xdgToplevel->base->initialized) {
        wlr_xdg_surface_schedule_configure(window->m_xdgToplevel->base);
    }
}

void Window::onRequestFullscreen(void* owner, void* data) {
    Window* window = static_cast<Window*>(owner);

    if (window->m_xdgToplevel->base->initialized) {
        wlr_xdg_surface_schedule_configure(window->m_xdgToplevel->base);
    }
}
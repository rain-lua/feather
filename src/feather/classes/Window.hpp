#pragma once

#include "../../include/Defines.hpp"

#include "../common/Vector2D.hpp"
#include "../listener/Listener.hpp"

class Window {
  public:
    Window(wlr_xdg_toplevel* toplevel);

    wlr_xdg_toplevel* xdg() const {
        return m_toplevel;
    };

    wlr_xdg_surface* xdgSurface() const {
        return m_toplevel->base;
    }

    wlr_surface* surface() const {
        return m_toplevel->base->surface;
    }

    bool        m_mapped = false;

    Vector2D    m_pos;

    static void map(void* owner, void* data);
    static void unmap(void* owner, void* data);
    static void commit(void* owner, void* data);
    static void destroy(void* owner, void* data);
    static void requestMove(void* owner, void* data);
    static void requestResize(void* owner, void* data);
    static void requestMaximize(void* owner, void* data);
    static void requestFullscreen(void* owner, void* data);

    Listener    m_map;
    Listener    m_unmap;
    Listener    m_commit;
    Listener    m_destroy;
    Listener    m_requestMove;
    Listener    m_requestResize;
    Listener    m_requestMaximize;
    Listener    m_requestFullscreen;

  private:
    wlr_xdg_toplevel* m_toplevel = nullptr;
};
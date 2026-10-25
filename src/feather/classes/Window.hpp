#pragma once

#include "../../include/Defines.hpp"
#include "../listener/Listener.hpp"

class Window {
  public:
    Window(wlr_xdg_toplevel* xdgToplevel) {
        init(xdgToplevel);
    };

    // ----------------------------------------------------

    void              init(wlr_xdg_toplevel* xdgToplevel);

    wlr_xdg_toplevel* m_xdgToplevel = nullptr;
    wlr_scene_tree*   m_sceneTree   = nullptr;

    // ----------------------------------------------------

    static void       onMap(void* owner, void* data);
    static void       onUnmap(void* owner, void* data);
    static void       onCommit(void* owner, void* data);
    static void       onDestroy(void* owner, void* data);
    static void       onRequestMove(void* owner, void* data);
    static void       onRequestResize(void* owner, void* data);
    static void       onRequestMaximize(void* owner, void* data);
    static void       onRequestFullscreen(void* owner, void* data);

  private:
    Listener m_map;
    Listener m_unmap;
    Listener m_commit;
    Listener m_destroy;
    Listener m_requestMove;
    Listener m_requestResize;
    Listener m_requestMaximize;
    Listener m_requestFullscreen;
};
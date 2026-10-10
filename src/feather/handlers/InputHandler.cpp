#include "InputHandler.hpp"

#include "../../debug/Logger.hpp"
#include "../../feather/Feather.hpp"
#include "../../feather/misc/Misc.hpp"

void InputHandler::ResetCursorMode() {
    g_Feather->m_cursorMode = CURSOR_PASSTHROUGH;
}

void InputHandler::ProcessCursorMotion(uint32_t time) {
    if (g_Feather->m_cursorMode == CURSOR_MOVE) {
        return;
    }

    if (g_Feather->m_cursorMode == CURSOR_RESIZE) {
        return;
    }

    double          sx;
    double          sy;

    wlr_seat*       seat    = g_Feather->m_seat;
    wlr_surface*    surface = nullptr;

    wlr_scene_node* node    = wlr_scene_node_at(&g_Feather->m_scene->tree.node, g_Feather->m_cursor->x, g_Feather->m_cursor->y, &sx, &sy);

    if (!node) {
        wlr_cursor_set_xcursor(g_Feather->m_cursor, g_Feather->m_xcursorManager, "default");
    }

    if (node && node->type == WLR_SCENE_NODE_BUFFER) {
        wlr_scene_buffer*  scene_buffer  = wlr_scene_buffer_from_node(node);

        wlr_scene_surface* scene_surface = wlr_scene_surface_try_from_buffer(scene_buffer);

        if (scene_surface) {
            surface = scene_surface->surface;
        }
    }

    if (surface) {
        wlr_seat_pointer_notify_enter(seat, surface, sx, sy);

        wlr_seat_pointer_notify_motion(seat, time, sx, sy);
    } else {
        wlr_seat_pointer_clear_focus(seat);
    }
}
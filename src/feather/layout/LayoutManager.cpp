#include "LayoutManager.hpp"

#include "../../debug/Logger.hpp"
#include "../../feather/Feather.hpp"

#include "../classes/Window.hpp"

LayoutManager::LayoutManager() {
    m_layout     = g_Feather->m_ConfigManager->getString("layout.mode");
    m_masterFact = g_Feather->m_ConfigManager->getFloat("layout.master.factor");
}

void LayoutManager::reloadConfig() {
    m_layout     = g_Feather->m_ConfigManager->getString("layout.mode");
    m_masterFact = g_Feather->m_ConfigManager->getFloat("layout.master.factor");

    tile();
}

void LayoutManager::tile() {
    if (g_Feather->m_windows.empty()) {
        return;
    }

    wlr_box box;
    wlr_output_layout_get_box(g_Feather->m_outputLayout, nullptr, &box);

    const int width  = box.width;
    const int height = box.height;

    if (m_layout != "master") {
        return;
    }

    const size_t count  = g_Feather->m_windows.size();

    Window*      master = g_Feather->m_windows.back().get();

    if (count == 1) {
        wlr_scene_node_set_position(&master->m_sceneTree->node, box.x, box.y);

        wlr_xdg_toplevel_set_size(master->m_xdgToplevel, width, height);

        return;
    }

    const int masterWidth = static_cast<int>(width * m_masterFact);
    const int stackWidth  = width - masterWidth;
    const int stackCount  = static_cast<int>(count - 1);

    wlr_scene_node_set_position(&master->m_sceneTree->node, box.x, box.y);

    wlr_xdg_toplevel_set_size(master->m_xdgToplevel, masterWidth, height);

    for (int i = 0; i < stackCount; ++i) {
        Window*   window = g_Feather->m_windows[i].get();

        const int y1     = (i * height) / stackCount;
        const int y2     = ((i + 1) * height) / stackCount;

        wlr_scene_node_set_position(&window->m_sceneTree->node, box.x + masterWidth, box.y + y1);

        wlr_xdg_toplevel_set_size(window->m_xdgToplevel, stackWidth, y2 - y1);
    }
}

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

    std::vector<Window*> windows;

    for (std::unique_ptr<Window>& w : g_Feather->m_windows) {
        Window* window = w.get();

        if (!window || !window->m_mapped) {
            continue;
        }

        windows.push_back(window);
    }

    const size_t count = windows.size();

    if (count == 0) {
        return;
    }

    if (count == 1) {
        Window* window = windows[0];

        window->m_pos  = Vector2D(box.x, box.y);

        wlr_xdg_toplevel_set_size(window->xdg(), box.width, box.height);

        return;
    }

    const int masterWidth = std::clamp(static_cast<int>(box.width * m_masterFact), 1, box.width - 1);
    const int stackWidth  = box.width - masterWidth;

    Window*   master      = windows[0];

    master->m_pos         = Vector2D(box.x, box.y);

    wlr_xdg_toplevel_set_size(master->xdg(), masterWidth, box.height);

    const size_t stackCount = count - 1;

    for (size_t i = 0; i < stackCount; ++i) {
        Window*   window       = windows[i + 1];

        const int y1           = (i * box.height) / stackCount;
        const int y2           = ((i + 1) * box.height) / stackCount;

        const int windowHeight = y2 - y1;

        window->m_pos          = Vector2D(box.x + masterWidth, box.y + y1);

        wlr_xdg_toplevel_set_size(window->xdg(), stackWidth, windowHeight);
    }
}
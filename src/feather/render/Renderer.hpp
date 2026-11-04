#pragma once

#include "../../include/Defines.hpp"

#include "../classes/Window.hpp"
#include "../classes/output/Monitor.hpp"

struct RenderData {
    wlr_render_pass* pass = nullptr;

    double           x    = 0.0;
    double           y    = 0.0;
};

class FRenderer {
  public:
    void renderMonitor(Monitor* monitor);

  private:
    void        renderWindow(Monitor* monitor, Window* window, wlr_render_pass* pass);

    static void sendFrameDone(wlr_surface* surface, int sx, int sy, void* data);
    static void renderSurface(wlr_surface* surface, int sx, int sy, void* data);
};
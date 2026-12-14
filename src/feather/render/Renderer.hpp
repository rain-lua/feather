#pragma once

#include "gles2/resources/Renderbuffer.hpp"

#include "../classes/Monitor.hpp"
#include "../classes/Window.hpp"

#include <memory>
#include <vector>

struct RenderData {
    timespec*    when;

    wlr_surface* surface;

    double       x, y;
};

class FRenderer {
  public:
    void                                       renderMonitor(Monitor* monitor);
    void                                       renderWindow(Window* window, timespec* now);

    Renderbuffer*                              createRB(wlr_buffer* buffer);

    Renderbuffer*                              m_currentRB;
    std::vector<std::unique_ptr<Renderbuffer>> m_renderbuffers;

  private:
    static void renderSurface(wlr_surface* surface, int x, int y, void* data);
};
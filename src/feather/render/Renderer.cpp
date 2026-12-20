#include "Renderer.hpp"

#include "../Feather.hpp"

#include "../../debug/Logger.hpp"
#include "../common/Box.hpp"

#include "gles2/resources/Renderbuffer.hpp"

#include <utility>

Renderbuffer* FRenderer::createRB(wlr_buffer* buffer) {
    for (std::unique_ptr<Renderbuffer>& rb : m_renderbuffers) {
        if (rb && rb->buf() == buffer) {
            return rb.get();
        }
    }

    std::unique_ptr<Renderbuffer> rb = std::make_unique<Renderbuffer>();

    if (!rb->create(buffer)) {
        return nullptr;
    }

    return m_renderbuffers.emplace_back(std::move(rb)).get();
}

void FRenderer::renderSurface(wlr_surface* surface, int sx, int sy, void* data) {
    const RenderData* renderData = static_cast<RenderData*>(data);
    
    if (!surface) {
        return;
    }

    wlr_texture* texture = wlr_surface_get_texture(surface);

    if (!texture) {
        return;
    }

    Texture           tex        = {texture};
    const Box         box        = {renderData->x + sx, renderData->y + sy, static_cast<double>(surface->current.width), static_cast<double>(surface->current.height)};

    g_Feather->m_GLES2->renderTexture(&tex, box, 1.0f);

    wlr_surface_send_frame_done(surface, renderData->when);
}

void FRenderer::renderWindow(Window* window, timespec* when) {
    if (!window || !window->m_mapped) {
        return;
    }

    RenderData data      = {when};

    data.surface         = window->surface();

    const Vector2D& pos  = window->m_pos;

    data.x               = pos.m_x;
    data.y               = pos.m_y;

    wlr_surface_for_each_surface(data.surface, renderSurface, &data);
}

void FRenderer::renderMonitor(Monitor* monitor) {
    if (!monitor || !monitor->m_wlrOutput) {
        return;
    }

    wlr_output* output = monitor->m_wlrOutput;

    if (!output->enabled) {
        return;
    }

    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    if (!g_Feather->m_FEGL->makeCurrent()) {
        Logger::log(LogLevel::ERROR, "Could not make EGL context current!");
        return;
    }

    wlr_output_state state;
    wlr_output_state_init(&state);

    if (!wlr_output_configure_primary_swapchain(output, &state, &output->swapchain)) {
        wlr_output_state_finish(&state);
        return;
    }

    wlr_buffer*   buffer = wlr_swapchain_acquire(output->swapchain);
    Renderbuffer* rb     = createRB(buffer);

    if (!rb) {
        Logger::log(LogLevel::ERROR, "Failed to create renderbuffer!");

        wlr_buffer_unlock(buffer);
        wlr_output_state_finish(&state);

        return;
    }

    rb->bind();

    m_currentRB = rb;

    if (!g_Feather->m_GLES2->begin(monitor)) {
        Logger::log(LogLevel::ERROR, "GLES2::begin() failed!");

        wlr_buffer_unlock(buffer);
        wlr_output_state_finish(&state);

        return;
    }

    for (const std::unique_ptr<Window>& window : g_Feather->m_windows) {
        if (!window || !window->surface()) {
            continue;
        }

        renderWindow(window.get(), &now);
    }

    g_Feather->m_GLES2->end();

    wlr_output_state_set_buffer(&state, buffer);

    wlr_buffer_unlock(buffer);

    wlr_output_commit_state(output, &state);
    wlr_output_state_finish(&state);
}
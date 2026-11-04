#include "Renderer.hpp"

#include "../Feather.hpp"

void FRenderer::sendFrameDone(wlr_surface* surface, int, int, void* data) {
    timespec* when = static_cast<timespec*>(data);

    wlr_surface_send_frame_done(surface, when);
}

void FRenderer::renderSurface(wlr_surface* surface, int sx, int sy, void* data) {
    RenderData* renderData = static_cast<RenderData*>(data);

    if (!surface || !renderData || !renderData->pass) {
        return;
    }

    wlr_texture* texture = wlr_surface_get_texture(surface);

    if (!texture) {
        return;
    }

    wlr_fbox sourceBox{};

    wlr_surface_get_buffer_source_box(surface, &sourceBox);

    wlr_render_texture_options options{};

    options.texture        = texture;
    options.src_box        = sourceBox;

    options.dst_box.x      = renderData->x + sx;
    options.dst_box.y      = renderData->y + sy;

    options.dst_box.width  = surface->current.width;
    options.dst_box.height = surface->current.height;

    options.transform      = surface->current.transform;

    options.filter_mode    = WLR_SCALE_FILTER_BILINEAR;
    options.blend_mode     = WLR_RENDER_BLEND_MODE_PREMULTIPLIED;

    wlr_render_pass_add_texture(renderData->pass, &options);
}

void FRenderer::renderWindow(Monitor* monitor, Window* window, wlr_render_pass* pass) {
    if (!monitor || !window || !window->m_mapped || !window->xdg()) {
        return;
    }

    if (!window->surface()) {
        return;
    }

    RenderData data;

    data.pass = pass;

    data.x    = window->m_pos.x;
    data.y    = window->m_pos.y;

    wlr_surface_for_each_surface(window->surface(), renderSurface, &data);
}

void FRenderer::renderMonitor(Monitor* monitor) {
    if (!monitor || !monitor->m_wlrOutput) {
        return;
    }

    wlr_output* output = monitor->m_wlrOutput;

    if (!output->enabled) {
        return;
    }

    wlr_output_state state{};
    wlr_output_state_init(&state);

    wlr_render_pass* pass = wlr_output_begin_render_pass(output, &state, nullptr);

    if (!pass) {
        wlr_output_state_finish(&state);

        return;
    }

    wlr_render_rect_options background{};

    // let's make a default background

    background.box        = {.x = 0, .y = 0, .width = output->width, .height = output->height};
    background.color      = {.r = 0.1f, .g = 0.1f, .b = 0.1f, .a = 1.0f};

    background.blend_mode = WLR_RENDER_BLEND_MODE_NONE;

    wlr_render_pass_add_rect(pass, &background);

    for (const std::unique_ptr<Window>& window : g_Feather->m_windows) {
        renderWindow(monitor, window.get(), pass);
    }

    wlr_output_add_software_cursors_to_render_pass(output, pass, nullptr);

    if (!wlr_render_pass_submit(pass)) {
        wlr_output_state_finish(&state);

        return;
    }

    wlr_output_commit_state(output, &state);

    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    for (const std::unique_ptr<Window>& window : g_Feather->m_windows) {
        if (!window->m_mapped || !window->xdg()) {
            continue;
        }

        if (!window->surface()) {
            continue;
        }

        wlr_surface_for_each_surface(window->surface(), sendFrameDone, &now);
    }

    wlr_output_state_finish(&state);
}
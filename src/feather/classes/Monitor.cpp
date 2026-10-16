#include "Monitor.hpp"
#include "../../debug/Logger.hpp"
#include "../Feather.hpp"
#include "../misc/Misc.hpp"

Monitor::Monitor(wlr_output* output) {
    Logger::log(LogLevel::INFO, "--- New Monitor Connected: %s ---", output->name);

    wlr_output_init_render(output, g_Feather->m_allocator, g_Feather->m_renderer);

    wlr_output_state state;

    wlr_output_state_init(&state);
    wlr_output_state_set_enabled(&state, true);

    MonitorConfig*   config = g_Feather->m_ConfigManager->getMonitorConfig(output->name);

    wlr_output_mode* mode   = nullptr;

    if (!config) {
        Logger::log(LogLevel::WARN, "No monitor config found for %s, using preferred mode", output->name);
    } else {
        Logger::log(LogLevel::INFO, "Found config for %s: %dx%d@%.3f", config->m_outputName.c_str(), config->m_width, config->m_height, config->m_refresh);

        wlr_output_mode* candidate;

        int32_t          targetRefreshMhz = static_cast<int32_t>(std::round(config->m_refresh * 1000.0f));

        int32_t          bestDifference   = 500; // 0.5 hz

        wl_list_for_each(candidate, &output->modes, link) {
            if (candidate->width != config->m_width || candidate->height != config->m_height) {
                continue;
            }

            // if the config says 120 hz, but the actual mode is ~119.997 hz (picks the closest mode to
            // what the config says)

            int32_t currentDifference = std::abs(candidate->refresh - targetRefreshMhz);

            if (currentDifference < bestDifference) {
                bestDifference = currentDifference;
                mode           = candidate;
            }
        }

        if (!mode) {
            Logger::log(LogLevel::WARN,
                        "Requested mode %dx%d@%.3f is unavailable on %s, "
                        "using preferred mode",
                        config->m_width, config->m_height, config->m_refresh, output->name);
        }
    }

    if (!mode) {
        mode = wlr_output_preferred_mode(output);
    }

    if (mode) {
        Logger::log(LogLevel::INFO, "Using mode %dx%d@%.3fHz for %s", mode->width, mode->height, mode->refresh / 1000.0, output->name);

        wlr_output_state_set_mode(&state, mode);
    } else {
        Logger::log(LogLevel::WARN, "No output mode available for %s", output->name);
    }

    wlr_output_commit_state(output, &state);
    wlr_output_state_finish(&state);

    m_wlrOutput = output;

    m_frame.connect(&output->events.frame, this, &Monitor::onFrame);
    m_requestState.connect(&output->events.request_state, this, &Monitor::onRequestState);
    m_destroy.connect(&output->events.destroy, this, &Monitor::onDestroy);

    wlr_output_layout_output* lOutput     = wlr_output_layout_add_auto(g_Feather->m_outputLayout, output);
    wlr_scene_output*         sceneOutput = wlr_scene_output_create(g_Feather->m_scene, output);

    wlr_scene_output_layout_add_output(g_Feather->m_sceneLayout, lOutput, sceneOutput);
}

Monitor::~Monitor() {
    Logger::log(LogLevel::INFO, "--- Monitor %s Disconnected ---", m_wlrOutput->name);

    m_frame.disconnect();
    m_requestState.disconnect();
    m_destroy.disconnect();
}

void Monitor::onFrame(void* owner, void* data) {
    Monitor*          monitor     = static_cast<Monitor*>(owner);

    wlr_scene*        scene       = g_Feather->m_scene;
    wlr_scene_output* sceneOutput = wlr_scene_get_scene_output(scene, monitor->m_wlrOutput);

    wlr_scene_output_commit(sceneOutput, nullptr);

    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    wlr_scene_output_send_frame_done(sceneOutput, &now);
}

void Monitor::onRequestState(void* owner, void* data) {
    Monitor*                              monitor = static_cast<Monitor*>(owner);

    const wlr_output_event_request_state* event   = static_cast<wlr_output_event_request_state*>(data);

    wlr_output_commit_state(monitor->m_wlrOutput, event->state);
}

void Monitor::onDestroy(void* owner, void* data) {
    Monitor* monitor = static_cast<Monitor*>(owner);

    g_Feather->removeFromVector(g_Feather->m_outputs, monitor);
}
#include "Monitor.hpp"

#include "../Feather.hpp"
#include "../misc/Misc.hpp"

#include "../../debug/Logger.hpp"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdlib>

void Monitor::init(wlr_output* output) {
    Logger::log(LogLevel::INFO, "--- New Monitor Connected: %s ---", output->name);

    m_name = output->name;

    wlr_output_init_render(output, g_Feather->m_allocator, g_Feather->m_renderer);

    wlr_output_state state;
    wlr_output_state_init(&state);

    wlr_output_state_set_enabled(&state, true);

    MonitorConfig*   config    = g_Feather->m_ConfigManager->getMonitorConfig(m_name);

    wlr_output_mode* mode      = nullptr;
    wlr_output_mode* candidate = nullptr;

    if (config) {
        Logger::log(LogLevel::INFO, "Found config for %s: %dx%d@%.3f", config->m_outputName.c_str(), config->m_width, config->m_height, config->m_refresh);

        const int targetRefreshMhz = static_cast<int>(std::round(config->m_refresh * 1000.0f));

        int       bestDifference   = INT_MAX;

        wl_list_for_each(candidate, &output->modes, link) {
            if (candidate->width != config->m_width || candidate->height != config->m_height) {
                continue;
            }

            const int difference = std::abs(candidate->refresh - targetRefreshMhz);

            if (!mode || difference < bestDifference) {
                bestDifference = difference;
                mode           = candidate;
            }
        }

        if (!mode) {
            wl_list_for_each(candidate, &output->modes, link) {
                if (candidate->width == config->m_width && candidate->height == config->m_height) {
                    mode = candidate;
                    break;
                }
            }
        }

        if (!mode && !wl_list_empty(&output->modes)) {
            double bestScore = DBL_MAX;

            wl_list_for_each(candidate, &output->modes, link) {
                const double widthDiff  = candidate->width - config->m_width;
                const double heightDiff = candidate->height - config->m_height;

                const double score      = widthDiff * widthDiff + heightDiff * heightDiff;

                if (score < bestScore) {
                    bestScore = score;
                    mode      = candidate;
                }
            }
        }

        if (!mode) {
            Logger::log(LogLevel::WARN, "Requested mode %dx%d@%.3f unavailable on %s", config->m_width, config->m_height, config->m_refresh, m_name.c_str());
        }
    } else {
        Logger::log(LogLevel::WARN, "No monitor config found for %s", m_name.c_str());
    }

    if (!mode) {
        mode = wlr_output_preferred_mode(output);
    }

    if (!mode && output->width > 0 && output->height > 0) {
        Logger::log(LogLevel::WARN, "No advertised modes for %s", m_name.c_str());

        m_size = Vector2D(output->width, output->height);
    }

    if (mode) {
        Logger::log(LogLevel::INFO, "Using mode %dx%d@%.3fHz for %s", mode->width, mode->height, mode->refresh / 1000.0, m_name.c_str());

        wlr_output_state_set_mode(&state, mode);

        m_size = Vector2D(mode->width, mode->height);
    } else if (output->width <= 0 || output->height <= 0) {
        Logger::log(LogLevel::WARN, "No output mode or existing dimensions available for %s", m_name.c_str());
    }

    if (!wlr_output_commit_state(output, &state)) {
        Logger::log(LogLevel::ERROR, "Failed to commit initial output state for %s", m_name.c_str());
    }

    wlr_output_state_finish(&state);

    m_wlrOutput = output;

    m_frame.connect(&output->events.frame, this, &Monitor::onFrame);
    m_requestState.connect(&output->events.request_state, this, &Monitor::onRequestState);
    m_destroy.connect(&output->events.destroy, this, &Monitor::onDestroy);

    wlr_output_layout_add_auto(g_Feather->m_outputLayout, output);
}

void Monitor::onFrame(void* owner, void*) {
    Monitor* monitor = static_cast<Monitor*>(owner);

    if (!monitor || !monitor->m_wlrOutput) {
        return;
    }

    g_Feather->m_FRenderer->renderMonitor(monitor);
}

void Monitor::onDestroy(void* owner, void*) {
    Monitor* monitor = static_cast<Monitor*>(owner);

    Logger::log(LogLevel::INFO, "--- Monitor %s Disconnected ---", monitor->m_name.c_str());

    monitor->m_frame.disconnect();
    monitor->m_requestState.disconnect();
    monitor->m_destroy.disconnect();

    g_Feather->removeFromVector(g_Feather->m_outputs, monitor);
}

void Monitor::onRequestState(void* owner, void* data) {
    const wlr_output_event_request_state* event   = static_cast<wlr_output_event_request_state*>(data);

    Monitor*                              monitor = static_cast<Monitor*>(owner);

    wlr_output_commit_state(monitor->m_wlrOutput, event->state);
}
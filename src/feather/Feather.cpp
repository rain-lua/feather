#include "Feather.hpp"

#include "../debug/Logger.hpp"

#include "misc/Misc.hpp"

#include <signal.h>
#include <stdexcept>

static int handleSignal(int sig, void*) {
    Logger::log(LogLevel::INFO, "Received signal %d (%s)", sig, strsignal(sig));

    if (sig == SIGINT || sig == SIGTERM) {
        g_Feather->stop();
    }

    return 0;
}

Feather::Feather() {
    m_display = wl_display_create();

    if (!m_display) {
        throw std::runtime_error("Failed to create display!");
    }

    m_eventLoop = wl_display_get_event_loop(m_display);
    m_backend   = wlr_backend_autocreate(m_eventLoop, nullptr);

    if (!m_backend) {
        throw std::runtime_error("Failed to create backend!");
    }

    m_renderer = wlr_renderer_autocreate(m_backend);

    if (!m_renderer) {
        throw std::runtime_error("Failed to create renderer!");
    }

    wlr_renderer_init_wl_display(m_renderer, m_display);

    m_sigIntSource      = wl_event_loop_add_signal(m_eventLoop, SIGINT, handleSignal, nullptr);
    m_sigTermSource     = wl_event_loop_add_signal(m_eventLoop, SIGTERM, handleSignal, nullptr);

    m_allocator         = wlr_allocator_autocreate(m_backend, m_renderer);
    m_compositor        = wlr_compositor_create(m_display, 5, m_renderer);
    m_subcompositor     = wlr_subcompositor_create(m_display);
    m_dataDeviceManager = wlr_data_device_manager_create(m_display);
    m_outputLayout      = wlr_output_layout_create(m_display);

    if (!m_allocator) {
        throw std::runtime_error("Failed to create allocator!");
    }

    m_xdgShell = wlr_xdg_shell_create(m_display, 3);

    m_cursor   = wlr_cursor_create();
    wlr_cursor_attach_output_layout(m_cursor, m_outputLayout);

    m_xcursorManager = wlr_xcursor_manager_create(nullptr, 24);
    wlr_xcursor_manager_load(m_xcursorManager, 1);

    m_seat                 = wlr_seat_create(m_display, "seat0");

    m_xdgDecorationManager = wlr_xdg_decoration_manager_v1_create(m_display);
}

Feather::~Feather() {
    if (!m_cleaningUp) {
        cleanup();
    }
}

bool Feather::initialize() {
    m_FRenderer     = std::make_unique<FRenderer>();
    m_XWayland      = std::make_unique<XWayland>();

    m_ConfigManager = std::make_unique<ConfigManager>();
    m_InputManager  = std::make_unique<InputManager>();
    m_LayoutManager = std::make_unique<LayoutManager>();

    m_InputManager->resetCursorMode();

    addSignal(&m_backend->events.new_output, &m_newOutput, [](wl_listener*, void* data) {
        g_Feather->m_outputs.emplace(g_Feather->m_outputs.begin(), std::make_unique<Monitor>(static_cast<wlr_output*>(data)));
    });

    addSignal(&m_xdgShell->events.new_toplevel, &m_newWindow, [](wl_listener*, void* data) {
        g_Feather->m_windows.emplace(g_Feather->m_windows.begin(), std::make_unique<Window>(static_cast<wlr_xdg_toplevel*>(data)));
    });

    addSignal(&m_cursor->events.motion, &m_cursorMotion, [](wl_listener*, void* data) {
        wlr_pointer_motion_event* event = static_cast<wlr_pointer_motion_event*>(data);

        g_Feather->m_InputManager->onCursorMotion(event);
    });

    addSignal(&m_cursor->events.motion_absolute, &m_cursorMotionAbsolute, [](wl_listener*, void* data) {
        wlr_pointer_motion_absolute_event* event = static_cast<wlr_pointer_motion_absolute_event*>(data);

        g_Feather->m_InputManager->onCursorMotionAbs(event);
    });

    addSignal(&m_cursor->events.button, &m_cursorButton, [](wl_listener*, void* data) {
        wlr_pointer_button_event* event = static_cast<wlr_pointer_button_event*>(data);

        g_Feather->m_InputManager->onCursorButton(event);
    });

    addSignal(&m_cursor->events.axis, &m_cursorAxis, [](wl_listener*, void* data) {
        wlr_pointer_axis_event* event = static_cast<wlr_pointer_axis_event*>(data);

        g_Feather->m_InputManager->onCursorAxis(event);
    });

    addSignal(&m_cursor->events.frame, &m_cursorFrame, [](wl_listener*, void*) {
        g_Feather->m_InputManager->onCursorFrame();
    });

    addSignal(&m_backend->events.new_input, &m_newInput, [](wl_listener*, void* data) {
        wlr_input_device* device = static_cast<wlr_input_device*>(data);

        g_Feather->m_InputManager->onNewInput(device);
    });

    addSignal(&m_seat->events.request_set_cursor, &m_requestCursor, [](wl_listener*, void* data) {
        wlr_seat_pointer_request_set_cursor_event* event = static_cast<wlr_seat_pointer_request_set_cursor_event*>(data);

        g_Feather->m_InputManager->onRequestCursor(event);
    });

    addSignal(&m_seat->pointer_state.events.focus_change, &m_pointerFocusChange, [](wl_listener*, void* data) {
        wlr_seat_pointer_focus_change_event* event = static_cast<wlr_seat_pointer_focus_change_event*>(data);

        g_Feather->m_InputManager->onPointerFocusChange(event);
    });

    addSignal(&m_seat->events.request_set_selection, &m_requestSetSelection, [](wl_listener*, void* data) {
        wlr_seat_request_set_selection_event* event = static_cast<wlr_seat_request_set_selection_event*>(data);

        g_Feather->m_InputManager->onRequestSetSelection(event);
    });

    m_InputManager->newKeyboardGroup();

    const char* socket = wl_display_add_socket_auto(m_display);

    if (!socket) {
        Logger::log(LogLevel::CRITICAL, "Failed to ensure wayland display socket!");

        wlr_backend_destroy(m_backend);

        return false;
    }

    setenv("XDG_CURRENT_DESKTOP", "feather", 1);
    setenv("WAYLAND_DISPLAY", socket, 1);

    m_XWayland->setEnv();

    if (!wlr_backend_start(m_backend)) {
        Logger::log(LogLevel::CRITICAL, "Failed to start backend!");

        wlr_backend_destroy(m_backend);
        wl_display_destroy(m_display);

        return false;
    }

    m_ConfigManager->runStartupExecs();

    Logger::log(LogLevel::INFO, "========================================");
    Logger::log(LogLevel::INFO, " Feather initialized!");
    Logger::log(LogLevel::INFO, " socket: %s", socket);
    Logger::log(LogLevel::INFO, "========================================");

    return true;
}

void Feather::run() {
    Logger::log(LogLevel::INFO, "Running Feather...");

    wl_display_run(m_display);
}

void Feather::stop() {
    Logger::log(LogLevel::INFO, "Stopping Feather...");

    wl_display_terminate(m_display);
}

void Feather::cleanup() {
    Logger::log(LogLevel::INFO, "Exiting Feather...");

    if (!m_display) {
        return;
    }

    m_cleaningUp = true;

    unsetenv("WAYLAND_DISPLAY");
    unsetenv("XDG_CURRENT_DESKTOP");

    m_XWayland->unsetEnv();

    m_focusedWindow = nullptr;

    m_windows.clear();

    m_InputManager->clear();

    m_outputs.clear();

    wl_display_destroy_clients(m_display);

    removeWLList(&m_newWindow.link);

    removeWLList(&m_cursorMotion.link);
    removeWLList(&m_cursorMotionAbsolute.link);
    removeWLList(&m_cursorButton.link);
    removeWLList(&m_cursorAxis.link);
    removeWLList(&m_cursorFrame.link);

    removeWLList(&m_newInput.link);

    removeWLList(&m_requestCursor.link);
    removeWLList(&m_pointerFocusChange.link);
    removeWLList(&m_requestSetSelection.link);

    removeWLList(&m_newOutput.link);

    if (m_sigIntSource && m_sigTermSource) {
        wl_event_source_remove(m_sigIntSource);
        wl_event_source_remove(m_sigTermSource);
    }

    m_LayoutManager = nullptr;
    m_InputManager  = nullptr;
    m_ConfigManager = nullptr;

    m_XWayland      = nullptr;
    m_FRenderer     = nullptr;

    wlr_xcursor_manager_destroy(m_xcursorManager);
    wlr_cursor_destroy(m_cursor);

    wlr_allocator_destroy(m_allocator);
    wlr_renderer_destroy(m_renderer);
    wlr_backend_destroy(m_backend);
    wl_display_destroy(m_display);
}

Window* Feather::findWindowAt(double lx, double ly, wlr_surface** surface, double* sx, double* sy) {
    if (surface) {
        *surface = nullptr;
    }

    for (auto it = m_windows.rbegin(); it != m_windows.rend(); ++it) {
        Window* window = it->get();

        if (!window) {
            continue;
        }

        wlr_box      geometry = window->xdgSurface()->current.geometry;

        double       windowX  = lx - window->m_pos.x + geometry.x;
        double       windowY  = ly - window->m_pos.y + geometry.y;

        double       subX, subY;

        wlr_surface* found = wlr_xdg_surface_surface_at(window->xdgSurface(), windowX, windowY, &subX, &subY);

        if (!found) {
            continue;
        }

        if (surface) {
            *surface = found;
        }

        if (sx) {
            *sx = subX;
        }

        if (sy) {
            *sy = subY;
        }

        return window;
    }

    return nullptr;
}

void Feather::focusWindow(Window* window) {
    if (m_focusedWindow == window) {
        return;
    }

    Window* previous = nullptr;

    for (const std::unique_ptr<Window>& current : m_windows) {
        if (current.get() == m_focusedWindow) {
            previous = current.get();
            break;
        }
    }

    if (previous && previous->m_mapped) {
        wlr_xdg_toplevel_set_activated(previous->xdg(), false);
    }

    m_focusedWindow = nullptr;

    if (!window || !window->m_mapped) {
        wlr_seat_keyboard_clear_focus(m_seat);

        return;
    }

    auto it = std::find_if(m_windows.begin(), m_windows.end(), [window](const std::unique_ptr<Window>& current) {
        return current.get() == window;
    });

    if (it == m_windows.end()) {
        return;
    }

    if (std::next(it) != m_windows.end()) {
        std::rotate(it, std::next(it), m_windows.end());
    }

    m_focusedWindow = window;

    wlr_xdg_toplevel_set_activated(window->xdg(), true);

    wlr_keyboard* keyboard = wlr_seat_get_keyboard(m_seat);

    if (!keyboard) {
        wlr_seat_keyboard_clear_focus(m_seat);

        return;
    }

    wlr_seat_keyboard_notify_enter(m_seat, window->surface(), keyboard->keycodes, keyboard->num_keycodes, &keyboard->modifiers);
}

void Feather::closeWindow(Window* window) {
    if (window == nullptr || window->xdg() == nullptr) {
        return;
    }

    wlr_xdg_toplevel_send_close(window->xdg());
}
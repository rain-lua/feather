#include "Pointer.hpp"

#include "../../../debug/Logger.hpp"
#include "../../Feather.hpp"
#include "../../misc/Misc.hpp"

Pointer::Pointer(wlr_input_device* device) {
    Logger::log(LogLevel::INFO, "--- New Pointer Connected: %s ---", device->name);

    m_wlrDevice = device;

    m_destroy.connect(&device->events.destroy, this, &Pointer::onDestroy);

    wlr_cursor_attach_input_device(g_Feather->m_cursor, device);
}

Pointer::~Pointer() {
    Logger::log(LogLevel::INFO, "--- Pointer %s Disconnected ---", m_wlrDevice->name);

    m_destroy.disconnect();
}

void Pointer::onDestroy(void* owner, void* data) {
    Pointer* pointer = static_cast<Pointer*>(owner);

    g_Feather->removeFromVector(g_Feather->m_InputManager->m_pointers, pointer);
}
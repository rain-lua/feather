#include "Pointer.hpp"

#include "../../../debug/Logger.hpp"
#include "../../Feather.hpp"
#include "../../misc/Misc.hpp"

void Pointer::init(wlr_input_device* device) {
    Logger::log(LogLevel::INFO, "--- New Pointer Connected: %s ---", device->name);

    m_wlrDevice = device;
    m_name      = device->name;

    m_destroy.connect(&device->events.destroy, this, &Pointer::onDestroy);

    wlr_cursor_attach_input_device(g_Feather->m_cursor, device);
}

void Pointer::onDestroy(void* owner, void* data) {
    Pointer* pointer = static_cast<Pointer*>(owner);

    Logger::log(LogLevel::INFO, "--- Pointer %s Disconnected ---", pointer->m_name.c_str());

    pointer->m_destroy.disconnect();

    g_Feather->removeFromVector(g_Feather->m_InputManager->m_pointers, pointer);
}
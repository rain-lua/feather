#include "Pointer.hpp"
#include "../../debug/Logger.hpp"
#include "../Feather.hpp"
#include "../misc/Misc.hpp"

Pointer::Pointer(wlr_input_device* device) {
    m_wlrDevice = device;

    m_destroy.connect(&device->events.destroy, this, &Pointer::onDestroy);

    wlr_cursor_attach_input_device(g_Feather->m_cursor, device);
}

Pointer::~Pointer() {
    m_destroy.disconnect();
}

void Pointer::onDestroy(void* owner, void* data) {
    Pointer* pointer = static_cast<Pointer*>(owner);

    Logger::log(LogLevel::INFO, "--- Pointer Disconnected ---");

    g_Feather->removeFromVector(g_Feather->m_pointers, pointer);
}
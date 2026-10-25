#include "Listener.hpp"

Listener::Listener() : m_owner(nullptr), m_callback(nullptr) {
    m_listener.notify = &Listener::notify;
    wl_list_init(&m_listener.link);
}

Listener::~Listener() {
    disconnect();
}

void Listener::connect(wl_signal* signal, void* owner, Callback callback) {
    if (isConnected()) {
        disconnect();
    }

    m_owner    = owner;
    m_callback = callback;

    wl_signal_add(signal, &m_listener);
}

void Listener::disconnect() {
    if (!isConnected()) {
        return;
    }

    wl_list_remove(&m_listener.link);
    wl_list_init(&m_listener.link);

    m_owner    = nullptr;
    m_callback = nullptr;
}

bool Listener::isConnected() const {
    return !wl_list_empty(&m_listener.link);
}

void Listener::notify(wl_listener* listener, void* data) {
    Listener*      wrapper  = wl_container_of(listener, wrapper, m_listener);

    const Callback callback = wrapper->m_callback;
    void* const    owner    = wrapper->m_owner;

    if (callback) {
        callback(owner, data);
    }
}
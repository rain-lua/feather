#pragma once

#include "../../include/Defines.hpp"

class Listener {
  public:
    using Callback = void (*)(void*, void*);

    Listener();
    ~Listener();

    Listener(const Listener&)                     = delete;
    Listener(Listener&&)                          = delete;
    Listener&          operator=(const Listener&) = delete;
    Listener&          operator=(Listener&&)      = delete;

    void               connect(wl_signal* signal, void* owner, Callback callback);

    void               disconnect();

    [[nodiscard]] bool isConnected() const;

  private:
    static void notify(wl_listener* listener, void* data);

    wl_listener m_listener;
    void*       m_owner;
    Callback    m_callback;
};
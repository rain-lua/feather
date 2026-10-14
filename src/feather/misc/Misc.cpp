#include "Misc.hpp"

void addSignal(wl_signal* signal, wl_listener* listener, void (*callback)(wl_listener*, void*)) {
    addNotify(listener, callback);
    wl_signal_add(signal, listener);
}

void addNotify(wl_listener* listener, wl_notify_func_t callback) {
    listener->notify = callback;
}

void removeWLList(wl_list* elm) {
    wl_list_remove(elm);
}
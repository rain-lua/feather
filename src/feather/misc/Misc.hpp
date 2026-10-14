#pragma once

#include "../../include/Defines.hpp"

#include <memory>
#include <vector>

void                       addSignal(wl_signal* signal, wl_listener* listener, void (*callback)(wl_listener*, void*));
void                       addNotify(wl_listener* listener, wl_notify_func_t callback);

void                       removeWLList(wl_list* elm);

template <typename T> void erasePtr(std::vector<std::unique_ptr<T>>& vector, T* pointer) {
    std::erase_if(vector, [pointer](const std::unique_ptr<T>& el) {
        return el.get() == pointer;
    });
}
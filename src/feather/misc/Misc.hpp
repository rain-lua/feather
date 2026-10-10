#pragma once

#include "../../include/Defines.hpp"

#include <memory>
#include <vector>

void                       AddSignal(wl_signal* signal, wl_listener* listener, void (*callback)(wl_listener*, void*));
void                       AddNotify(wl_listener* listener, wl_notify_func_t callback);

void                       RemoveWLList(wl_list* elm);

template <typename T> void ErasePtr(std::vector<std::unique_ptr<T>>& vector, T* pointer) {
    std::erase_if(vector, [pointer](const std::unique_ptr<T>& el) { return el.get() == pointer; });
}
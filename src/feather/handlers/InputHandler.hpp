#pragma once

#include "../../include/Defines.hpp"

class InputHandler {
  public:
    InputHandler()  = default;
    ~InputHandler() = default;

    void ProcessCursorMotion(uint32_t time);
    void ResetCursorMode();
};
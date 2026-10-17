#pragma once

#include "../../include/Defines.hpp"

class LayoutManager {
  public:
    LayoutManager();

    std::string m_layout     = "master";
    float       m_masterFact = 0.0f;

    void        reloadConfig();
    void        tile();
};
#pragma once

#include "../../include/Defines.hpp"

class LayoutManager {
  public:
    LayoutManager();

    std::string m_layout;
    float       m_masterFact;

    void        tile();
};
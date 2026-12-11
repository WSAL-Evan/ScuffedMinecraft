#pragma once

#include <wv/pch.h>

namespace WillowVox
{
    inline void HashCombine(std::size_t& hash, std::size_t value)
    {
        hash = hash * 31 + value;
    }
}
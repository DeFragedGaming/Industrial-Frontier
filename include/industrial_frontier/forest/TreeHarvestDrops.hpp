#pragma once

#include <cstdint>

namespace industrial_frontier
{
    inline std::uint32_t FelledTreeStickDrop(std::uint64_t treeId)
    {
        std::uint64_t value = treeId + 0x9e3779b97f4a7c15ULL;
        value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
        value ^= value >> 31;
        if (value % 100ULL >= 60ULL)
            return 0;
        return 1 + static_cast<std::uint32_t>((value >> 12) % 3ULL);
    }
}

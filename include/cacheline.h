#pragma once
#include <new>
inline constexpr std::size_t CACHELINE = std::hardware_destructive_interference_size;

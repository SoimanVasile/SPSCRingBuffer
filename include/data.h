#pragma once
#include "cacheline.h"
#include <cstdint>
struct alignas(CACHELINE) Info{
    uint64_t timestamp, price;
};

static_assert(alignof(Info) == CACHELINE);
static_assert(sizeof(Info) == CACHELINE);


#pragma once
#include <cstdint>
namespace qhud {
constexpr unsigned version=0x31515306;
constexpr unsigned columns=5,rows=6,tw=288,th=232;
struct Frame {
    unsigned abi;
    int previous,active,next;
    uint64_t stamp;
};
static_assert(sizeof(Frame)==24);
using Query=bool(*)(Frame*,unsigned,unsigned);
}

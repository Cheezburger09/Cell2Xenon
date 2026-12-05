#pragma once

#include <cstdint>

#include "cell2xenon/translator/xenon_emitter.hpp"

namespace cell2xenon::translator {

bool translate_ppu_instruction(
    uint32_t word,
    XenonEmitter& emitter
);

} // namespace cell2xenon::translator

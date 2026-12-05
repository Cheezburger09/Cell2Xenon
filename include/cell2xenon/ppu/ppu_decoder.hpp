#pragma once

#include <cstdint>
#include <optional>

namespace cell2xenon::ppu {

enum class PpuOpcode {
    VADDUWM,
    VAND,
    VANDC,
    VOR,
    VNOR,
    VXOR,
    VNAND,
    VEQV,
    VORC
};

struct DecodedInstruction {
    PpuOpcode opcode;
    uint8_t vd;
    uint8_t va;
    uint8_t vb;
};

std::optional<DecodedInstruction> decode_instruction(uint32_t word);

} // namespace cell2xenon::ppu

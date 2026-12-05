#include "cell2xenon/ppu/ppu_decoder.hpp"

namespace cell2xenon::ppu {

std::optional<DecodedInstruction> decode_instruction(uint32_t word)
{
    const uint32_t primary_opcode = (word >> 26) & 0x3F;
    const uint32_t extended_opcode = word & 0x7FE;

    if (primary_opcode != 4) {
        return std::nullopt;
    }

    PpuOpcode opcode;

    switch (extended_opcode) {
        case 128:
            opcode = PpuOpcode::VADDUWM;
            break;

        case 1028:
            opcode = PpuOpcode::VAND;
            break;

        case 1092:
            opcode = PpuOpcode::VANDC;
            break;

        case 1156:
            opcode = PpuOpcode::VOR;
            break;

        case 1220:
            opcode = PpuOpcode::VXOR;
            break;
        case 1284:
            opcode = PpuOpcode::VNOR;
            break;
        case 1348:
            opcode = PpuOpcode::VNAND;
            break;
        case 1412:
            opcode = PpuOpcode::VEQV;
            break;
        case 1476:
            opcode = PpuOpcode::VORC;
            break;

        default:
            return std::nullopt;
    }

    return DecodedInstruction{
        opcode,
        static_cast<uint8_t>((word >> 21) & 0x1F),
        static_cast<uint8_t>((word >> 16) & 0x1F),
        static_cast<uint8_t>((word >> 11) & 0x1F)
    };
}

} // namespace cell2xenon::ppu

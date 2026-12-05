#include "cell2xenon/translator/ppu_to_xenon.hpp"

#include "cell2xenon/ppu/ppu_decoder.hpp"

namespace cell2xenon::translator {

bool translate_ppu_instruction(
    uint32_t word,
    XenonEmitter& emitter)
{
    const auto decoded = ppu::decode_instruction(word);

    if (!decoded) {
        return false;
    }

    switch (decoded->opcode) {
        case ppu::PpuOpcode::VADDUWM:
            emitter.emit_adduwm(decoded->vd, decoded->va, decoded->vb);
            return true;

        case ppu::PpuOpcode::VAND:
            emitter.emit_and(decoded->vd, decoded->va, decoded->vb);
            return true;

        case ppu::PpuOpcode::VANDC:
            emitter.emit_andc(decoded->vd, decoded->va, decoded->vb);
            return true;

        case ppu::PpuOpcode::VOR:
            emitter.emit_or(decoded->vd, decoded->va, decoded->vb);
            return true;

        case ppu::PpuOpcode::VXOR:
            emitter.emit_xor(decoded->vd, decoded->va, decoded->vb);
            return true;
        case ppu::PpuOpcode::VNOR:
            emitter.emit_nor(decoded->vd, decoded->va, decoded->vb);
            return true;
        case ppu::PpuOpcode::VNAND:
            emitter.emit_nand(decoded->vd, decoded->va, decoded->vb);
            return true;
        case ppu::PpuOpcode::VEQV:
            emitter.emit_eqv(decoded->vd, decoded->va, decoded->vb);
            return true;
        case ppu::PpuOpcode::VORC:
            emitter.emit_orc(decoded->vd, decoded->va, decoded->vb);
            return true;
    }

    return false;
}

} // namespace cell2xenon::translator

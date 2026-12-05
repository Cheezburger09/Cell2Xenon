#include "cell2xenon/ppu/ppu_decoder.hpp"

#include <cassert>
#include <cstdint>

using namespace cell2xenon::ppu;

static uint32_t encode(
    uint32_t xo,
    uint8_t vd,
    uint8_t va,
    uint8_t vb)
{
    return (4u << 26)
        | (static_cast<uint32_t>(vd) << 21)
        | (static_cast<uint32_t>(va) << 16)
        | (static_cast<uint32_t>(vb) << 11)
        | xo;
}

int main()
{
    struct TestCase {
        uint32_t xo;
        PpuOpcode expected;
    };

    const TestCase cases[] = {
        {1028, PpuOpcode::VAND},
        {1092, PpuOpcode::VANDC},
        {1156, PpuOpcode::VOR},
        {1220, PpuOpcode::VXOR},
        {128, PpuOpcode::VADDUWM},
        {1284, PpuOpcode::VNOR}
    };

    for (const auto& test : cases) {
        const auto decoded = decode_instruction(
            encode(test.xo, 7, 12, 19)
        );

        assert(decoded.has_value());
        assert(decoded->opcode == test.expected);
        assert(decoded->vd == 7);
        assert(decoded->va == 12);
        assert(decoded->vb == 19);
    }

    // O bit Rc não faz parte da identificação VX.
    const auto with_rc = decode_instruction(
        encode(1028, 3, 4, 5) | 1u
    );
    assert(with_rc.has_value());
    assert(with_rc->opcode == PpuOpcode::VAND);

    // Opcode principal incorreto.
    assert(!decode_instruction(
        (encode(1028, 1, 2, 3) & 0x03FFFFFFu)
    ).has_value());

    // XO desconhecido.
    assert(!decode_instruction(
        encode(100, 1, 2, 3)
    ).has_value());

    return 0;
}

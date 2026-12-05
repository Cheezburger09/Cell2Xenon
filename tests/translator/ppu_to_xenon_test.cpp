#include "cell2xenon/translator/ppu_to_xenon.hpp"

#include <cassert>
#include <cstdint>

using namespace cell2xenon::translator;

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
        XenonOpcode expected;
    };

    const TestCase cases[] = {
        {1028, XenonOpcode::VAND128},
        {1092, XenonOpcode::VANDC128},
        {1156, XenonOpcode::VOR128},
        {1220, XenonOpcode::VXOR128},
        {128, XenonOpcode::VADDUWM128}
    };

    for (const auto& test : cases) {
        XenonEmitter emitter;

        const bool translated = translate_ppu_instruction(
            encode(test.xo, 7, 12, 19),
            emitter
        );

        assert(translated);
        assert(emitter.instructions().size() == 1);

        const auto& instruction = emitter.instructions().front();

        assert(instruction.opcode == test.expected);
        assert(instruction.dst == 7);
        assert(instruction.src1 == 12);
        assert(instruction.src2 == 19);
    }

    // VNOR é implementado como OR seguido de NOT.
    XenonEmitter vnor_emitter;
    assert(translate_ppu_instruction(
        encode(1284, 7, 12, 19), vnor_emitter
    ));
    assert(vnor_emitter.instructions().size() == 3);

    XenonEmitter emitter;
    assert(!translate_ppu_instruction(0, emitter));
    assert(emitter.instructions().empty());

    return 0;
}

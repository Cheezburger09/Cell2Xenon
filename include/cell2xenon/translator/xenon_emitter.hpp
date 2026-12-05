#pragma once

#include <cstdint>
#include <vector>

namespace cell2xenon::translator {

using RegisterId = uint32_t;

// IDs com o bit mais alto ligado são reservados para temporários virtuais.
constexpr RegisterId VIRTUAL_REGISTER_BASE = 0x80000000u;

enum class XenonOpcode {
    VSPLTISB,
    VAND128,
    VANDC128,
    VOR128,
    VXOR128,
    VADDUWM128
};

struct XenonInstruction {
    XenonOpcode opcode{};
    RegisterId dst{};
    RegisterId src1{};
    RegisterId src2{};
    int32_t immediate{};
};

class XenonEmitter {
public:
    void emit_not(RegisterId dst, RegisterId src);
    void emit_and(RegisterId dst, RegisterId a, RegisterId b);
    void emit_or(RegisterId dst, RegisterId a, RegisterId b);
    void emit_xor(RegisterId dst, RegisterId a, RegisterId b);
    void emit_adduwm(RegisterId dst, RegisterId a, RegisterId b);

    void emit_nand(RegisterId dst, RegisterId a, RegisterId b);
    void emit_nor(RegisterId dst, RegisterId a, RegisterId b);
    void emit_andc(RegisterId dst, RegisterId a, RegisterId b);
    void emit_orc(RegisterId dst, RegisterId a, RegisterId b);
    void emit_eqv(RegisterId dst, RegisterId a, RegisterId b);

    const std::vector<XenonInstruction>& instructions() const;
    void clear();

private:
    RegisterId allocate_temp();

    void emit_splat_byte(RegisterId dst, int32_t immediate);
    void emit_binary(
        XenonOpcode opcode,
        RegisterId dst,
        RegisterId a,
        RegisterId b
    );

    RegisterId next_temp_ = VIRTUAL_REGISTER_BASE;
    std::vector<XenonInstruction> instructions_;
};

} // namespace cell2xenon::translator

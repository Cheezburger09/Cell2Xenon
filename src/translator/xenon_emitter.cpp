#include "cell2xenon/translator/xenon_emitter.hpp"

#include <limits>
#include <stdexcept>

namespace cell2xenon::translator {

RegisterId XenonEmitter::allocate_temp()
{
    if (next_temp_ == std::numeric_limits<RegisterId>::max()) {
        throw std::overflow_error("Virtual register ID space exhausted");
    }

    return next_temp_++;
}

void XenonEmitter::emit_splat_byte(RegisterId dst, int32_t immediate)
{
    instructions_.push_back({
        XenonOpcode::VSPLTISB,
        dst,
        0,
        0,
        immediate
    });
}

void XenonEmitter::emit_binary(
    XenonOpcode opcode,
    RegisterId dst,
    RegisterId a,
    RegisterId b)
{
    instructions_.push_back({opcode, dst, a, b, 0});
}

void XenonEmitter::emit_not(RegisterId dst, RegisterId src)
{
    const RegisterId mask = allocate_temp();

    emit_splat_byte(mask, -1);
    emit_xor(dst, src, mask);
}

void XenonEmitter::emit_and(RegisterId dst, RegisterId a, RegisterId b)
{
    emit_binary(XenonOpcode::VAND128, dst, a, b);
}

void XenonEmitter::emit_or(RegisterId dst, RegisterId a, RegisterId b)
{
    emit_binary(XenonOpcode::VOR128, dst, a, b);
}

void XenonEmitter::emit_xor(RegisterId dst, RegisterId a, RegisterId b)
{
    emit_binary(XenonOpcode::VXOR128, dst, a, b);
}

void XenonEmitter::emit_adduwm(RegisterId dst, RegisterId a, RegisterId b)
{
    emit_binary(XenonOpcode::VADDUWM128, dst, a, b);
}

void XenonEmitter::emit_nand(RegisterId dst, RegisterId a, RegisterId b)
{
    const RegisterId temp = allocate_temp();

    emit_and(temp, a, b);
    emit_not(dst, temp);
}

void XenonEmitter::emit_nor(RegisterId dst, RegisterId a, RegisterId b)
{
    const RegisterId temp = allocate_temp();

    emit_or(temp, a, b);
    emit_not(dst, temp);
}

void XenonEmitter::emit_andc(RegisterId dst, RegisterId a, RegisterId b)
{
    emit_binary(XenonOpcode::VANDC128, dst, a, b);
}

void XenonEmitter::emit_orc(RegisterId dst, RegisterId a, RegisterId b)
{
    const RegisterId inverted = allocate_temp();

    emit_not(inverted, b);
    emit_or(dst, a, inverted);
}

void XenonEmitter::emit_eqv(RegisterId dst, RegisterId a, RegisterId b)
{
    const RegisterId temp = allocate_temp();

    emit_xor(temp, a, b);
    emit_not(dst, temp);
}

const std::vector<XenonInstruction>& XenonEmitter::instructions() const
{
    return instructions_;
}

void XenonEmitter::clear()
{
    instructions_.clear();
    next_temp_ = VIRTUAL_REGISTER_BASE;
}

} // namespace cell2xenon::translator

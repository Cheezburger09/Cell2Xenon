#include "cell2xenon/translator/xenon_emitter.hpp"
#include "cell2xenon/translator/ppu_to_xenon.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <unordered_map>

using namespace cell2xenon::translator;

using Vector = std::array<uint8_t, 16>;
using RegisterFile = std::unordered_map<RegisterId, Vector>;

enum class Operation {
    And, Or, Xor, Nand, Nor, Andc, Orc, Eqv
};

Vector reference_operation(Operation op, const Vector& a, const Vector& b)
{
    Vector result{};

    for (size_t i = 0; i < result.size(); ++i) {
        switch (op) {
        case Operation::And:  result[i] = a[i] & b[i]; break;
        case Operation::Or:   result[i] = a[i] | b[i]; break;
        case Operation::Xor:  result[i] = a[i] ^ b[i]; break;
        case Operation::Nand: result[i] = ~(a[i] & b[i]); break;
        case Operation::Nor:  result[i] = ~(a[i] | b[i]); break;
        case Operation::Andc: result[i] = a[i] & ~b[i]; break;
        case Operation::Orc:  result[i] = a[i] | ~b[i]; break;
        case Operation::Eqv:  result[i] = ~(a[i] ^ b[i]); break;
        }
    }

    return result;
}

// Interpretador limitado às instruções implementadas pelo XenonEmitter.
Vector execute(
    const XenonEmitter& emitter,
    RegisterId dst,
    const Vector& a,
    const Vector& b,
    RegisterId reg_a,
    RegisterId reg_b)
{
    RegisterFile registers;
    registers[reg_a] = a;
    registers[reg_b] = b;

    for (const XenonInstruction& instruction : emitter.instructions()) {
        switch (instruction.opcode) {
        case XenonOpcode::VSPLTISB: {
            Vector value{};
            value.fill(static_cast<uint8_t>(instruction.immediate));
            registers[instruction.dst] = value;
            break;
        }

        case XenonOpcode::VADDUWM128:
        case XenonOpcode::VAND128:
        case XenonOpcode::VANDC128:
        case XenonOpcode::VOR128:
        case XenonOpcode::VXOR128: {
            // Lê os operandos antes de escrever o destino.
            const Vector lhs = registers.at(instruction.src1);
            const Vector rhs = registers.at(instruction.src2);

            Vector result{};

            if (instruction.opcode == XenonOpcode::VADDUWM128) {
                for (size_t i = 0; i < 16; i += 4) {
                    uint32_t x = 0;
                    uint32_t y = 0;
                    for (size_t j = 0; j < 4; ++j) {
                        x = (x << 8) | lhs[i + j];
                        y = (y << 8) | rhs[i + j];
                    }
                    const uint32_t sum = x + y;
                    for (size_t j = 0; j < 4; ++j) {
                        result[i + j] = static_cast<uint8_t>(sum >> (24 - 8 * j));
                    }
                }
            } else {
            for (size_t i = 0; i < result.size(); ++i) {
                switch (instruction.opcode) {
                case XenonOpcode::VADDUWM128:
        case XenonOpcode::VAND128:
                    result[i] = lhs[i] & rhs[i];
                    break;
                case XenonOpcode::VANDC128:
                    result[i] = lhs[i] & static_cast<uint8_t>(~rhs[i]);
                    break;
                case XenonOpcode::VOR128:
                    result[i] = lhs[i] | rhs[i];
                    break;
                case XenonOpcode::VXOR128:
                    result[i] = lhs[i] ^ rhs[i];
                    break;
                default:
                    break;
                }
            }

            }
            registers[instruction.dst] = result;
            break;
        }
        }
    }

    return registers.at(dst);
}

void test_structure()
{
    XenonEmitter emitter;

    emitter.emit_nand(1, 2, 3);
    const auto& nand = emitter.instructions();

    assert(nand.size() == 3);
    assert(nand[0].opcode == XenonOpcode::VAND128);
    assert(nand[0].dst == VIRTUAL_REGISTER_BASE);
    assert(nand[1].opcode == XenonOpcode::VSPLTISB);
    assert(nand[1].immediate == -1);
    assert(nand[2].opcode == XenonOpcode::VXOR128);

    emitter.clear();
    emitter.emit_nor(4, 5, 6);
    const auto& nor = emitter.instructions();

    assert(nor.size() == 3);
    assert(nor[0].opcode == XenonOpcode::VOR128);
    assert(nor[1].opcode == XenonOpcode::VSPLTISB);
    assert(nor[2].opcode == XenonOpcode::VXOR128);

    emitter.clear();
    emitter.emit_orc(7, 8, 9);
    const auto& orc = emitter.instructions();

    assert(orc.size() == 3);
    assert(orc[0].opcode == XenonOpcode::VSPLTISB);
    assert(orc[1].opcode == XenonOpcode::VXOR128);
    assert(orc[2].opcode == XenonOpcode::VOR128);

    emitter.clear();
    emitter.emit_eqv(10, 11, 12);
    const auto& eqv = emitter.instructions();

    assert(eqv.size() == 3);
    assert(eqv[0].opcode == XenonOpcode::VXOR128);
    assert(eqv[1].opcode == XenonOpcode::VSPLTISB);
    assert(eqv[2].opcode == XenonOpcode::VXOR128);

    emitter.clear();
    emitter.emit_andc(13, 14, 15);
    const auto& andc = emitter.instructions();

    assert(andc.size() == 1);
    assert(andc[0].opcode == XenonOpcode::VANDC128);
    assert(andc[0].dst == 13);
    assert(andc[0].src1 == 14);
    assert(andc[0].src2 == 15);
}

void test_semantics()
{
    struct TestCase {
        Operation operation;
        void (*emit)(XenonEmitter&, RegisterId, RegisterId, RegisterId);
    };

    const TestCase cases[] = {
        {Operation::And,  [](auto& e, auto d, auto a, auto b) { e.emit_and(d, a, b); }},
        {Operation::Or,   [](auto& e, auto d, auto a, auto b) { e.emit_or(d, a, b); }},
        {Operation::Xor,  [](auto& e, auto d, auto a, auto b) { e.emit_xor(d, a, b); }},
        {Operation::Nand, [](auto& e, auto d, auto a, auto b) { e.emit_nand(d, a, b); }},
        {Operation::Nor,  [](auto& e, auto d, auto a, auto b) { e.emit_nor(d, a, b); }},
        {Operation::Andc, [](auto& e, auto d, auto a, auto b) { e.emit_andc(d, a, b); }},
        {Operation::Orc,  [](auto& e, auto d, auto a, auto b) { e.emit_orc(d, a, b); }},
        {Operation::Eqv,  [](auto& e, auto d, auto a, auto b) { e.emit_eqv(d, a, b); }}
    };

    Vector patterns[][2] = {
        {Vector{}, Vector{}},
        {Vector{}, Vector{0xFF}},
        {Vector{0xFF}, Vector{0xFF}},
        {Vector{0xAA}, Vector{0x55}}
    };

    // Adiciona um padrão com valores diferentes em cada byte.
    Vector varied_a{}, varied_b{};
    for (size_t i = 0; i < 16; ++i) {
        varied_a[i] = static_cast<uint8_t>(i * 13 + 7);
        varied_b[i] = static_cast<uint8_t>(i * 29 + 3);
    }

    for (const auto& test : cases) {
        for (const auto& pattern : patterns) {
            for (RegisterId destination : {1u, 2u, 3u}) {
                XenonEmitter emitter;
                test.emit(emitter, destination, 2, 3);

                const Vector expected =
                    reference_operation(test.operation, pattern[0], pattern[1]);

                const Vector actual =
                    execute(emitter, destination, pattern[0], pattern[1], 2, 3);

                assert(actual == expected);
            }
        }

        // Também testa os dois operandos com valores distintos por byte.
        XenonEmitter emitter;
        test.emit(emitter, 1, 2, 3);

        assert(
            execute(emitter, 1, varied_a, varied_b, 2, 3) ==
            reference_operation(test.operation, varied_a, varied_b)
        );

        // Testa a == b e destino igual ao registrador de entrada.
        emitter.clear();
        test.emit(emitter, 2, 2, 2);

        assert(
            execute(emitter, 2, varied_a, varied_a, 2, 2) ==
            reference_operation(test.operation, varied_a, varied_a)
        );
    }
}



uint32_t read_be32(const Vector& v, size_t offset)
{
    return (static_cast<uint32_t>(v[offset]) << 24)
         | (static_cast<uint32_t>(v[offset + 1]) << 16)
         | (static_cast<uint32_t>(v[offset + 2]) << 8)
         | static_cast<uint32_t>(v[offset + 3]);
}

void write_be32(Vector& v, size_t offset, uint32_t value)
{
    v[offset]     = static_cast<uint8_t>(value >> 24);
    v[offset + 1] = static_cast<uint8_t>(value >> 16);
    v[offset + 2] = static_cast<uint8_t>(value >> 8);
    v[offset + 3] = static_cast<uint8_t>(value);
}

Vector reference_adduwm(const Vector& a, const Vector& b)
{
    Vector result{};

    for (size_t i = 0; i < 16; i += 4) {
        write_be32(result, i, read_be32(a, i) + read_be32(b, i));
    }

    return result;
}

void test_adduwm_semantics()
{
    Vector a{}, b{};

    // Soma normal, overflow e valores diferentes nas quatro palavras.
    const uint32_t values_a[] = {
        10, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x12345678u
    };
    const uint32_t values_b[] = {
        20, 1, 1, 0x11111111u
    };

    for (size_t i = 0; i < 4; ++i) {
        write_be32(a, i * 4, values_a[i]);
        write_be32(b, i * 4, values_b[i]);
    }

    XenonEmitter emitter;
    emitter.emit_adduwm(1, 2, 3);

    assert(emitter.instructions().size() == 1);
    assert(emitter.instructions()[0].opcode == XenonOpcode::VADDUWM128);

    const Vector expected = reference_adduwm(a, b);
    const Vector actual = execute(emitter, 1, a, b, 2, 3);

    assert(actual == expected);
    assert(read_be32(actual, 0) == 30);
    assert(read_be32(actual, 4) == 0);
    assert(read_be32(actual, 8) == 0x80000000u);
    assert(read_be32(actual, 12) == 0x23456789u);

    // Testa alias: destino igual ao primeiro operando.
    XenonEmitter alias_emitter;
    alias_emitter.emit_adduwm(2, 2, 3);

    assert(
        execute(alias_emitter, 2, a, b, 2, 3) == expected
    );
}

void test_ppu_vnor_integration()
{
    constexpr uint32_t ppu_vnor =
        (4u << 26) |
        (7u << 21) |
        (12u << 16) |
        (19u << 11) |
        1284u;

    const Vector a{
        0x00, 0xFF, 0x55, 0xAA,
        0x12, 0x34, 0x56, 0x78,
        0x80, 0x01, 0xFE, 0x7F,
        0x33, 0xCC, 0x5A, 0xA5
    };

    const Vector b{
        0xFF, 0x00, 0xAA, 0x55,
        0x21, 0x43, 0x65, 0x87,
        0x7F, 0xFE, 0x01, 0x80,
        0xCC, 0x33, 0xA5, 0x5A
    };

    XenonEmitter emitter;

    assert(translate_ppu_instruction(ppu_vnor, emitter));
    assert(emitter.instructions().size() == 3);

    const Vector actual = execute(emitter, 7, a, b, 12, 19);
    const Vector expected = reference_operation(Operation::Nor, a, b);

    assert(actual == expected);
}

int main()
{
    test_structure();
    test_semantics();
    test_adduwm_semantics();
    test_ppu_vnor_integration();

    std::cout << "All XenonEmitter tests passed.\n";
    return 0;
}
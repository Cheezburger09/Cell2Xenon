#include <array>
#include <cstdint>
#include <cstdio>

#include "spu_helpers.h"

static u128 make_u128(uint64_t hi, uint64_t lo) {
    u128 value{};
    value._u64[0] = hi;
    value._u64[1] = lo;
    return value;
}

static bool equal_u128(const u128& a, const u128& b) {
    return a._u64[0] == b._u64[0] &&
           a._u64[1] == b._u64[1];
}

static u128 expected_and(u128 a, u128 b) {
    return make_u128(a._u64[0] & b._u64[0],
                     a._u64[1] & b._u64[1]);
}

static u128 expected_or(u128 a, u128 b) {
    return make_u128(a._u64[0] | b._u64[0],
                     a._u64[1] | b._u64[1]);
}

static u128 expected_xor(u128 a, u128 b) {
    return make_u128(a._u64[0] ^ b._u64[0],
                     a._u64[1] ^ b._u64[1]);
}

static u128 expected_andc(u128 a, u128 b) {
    return make_u128(a._u64[0] & ~b._u64[0],
                     a._u64[1] & ~b._u64[1]);
}

static u128 expected_nand(u128 a, u128 b) {
    return make_u128(~(a._u64[0] & b._u64[0]),
                     ~(a._u64[1] & b._u64[1]));
}

static u128 expected_nor(u128 a, u128 b) {
    return make_u128(~(a._u64[0] | b._u64[0]),
                     ~(a._u64[1] | b._u64[1]));
}

static u128 expected_orc(u128 a, u128 b) {
    return make_u128(a._u64[0] | ~b._u64[0],
                     a._u64[1] | ~b._u64[1]);
}

struct TestCase {
    const char* name;
    u128 a;
    u128 b;
};

int main() {
    const std::array<TestCase, 9> cases{{
        {"zero", make_u128(0, 0), make_u128(0, 0)},
        {"ones", make_u128(~0ULL, ~0ULL), make_u128(~0ULL, ~0ULL)},
        {"zero_vs_ones", make_u128(0, 0), make_u128(~0ULL, ~0ULL)},
        {"ones_vs_zero", make_u128(~0ULL, ~0ULL), make_u128(0, 0)},
        {"alternating", make_u128(0xAAAAAAAAAAAAAAAAULL, 0x5555555555555555ULL),
                        make_u128(0x5555555555555555ULL, 0xAAAAAAAAAAAAAAAAULL)},
        {"asymmetric", make_u128(0x0123456789ABCDEFULL, 0xFEDCBA9876543210ULL),
                       make_u128(0xF0F0F0F00F0F0F0FULL, 0x3333CCCC5555AAAAULL)},
        {"equal_operands", make_u128(0x123456789ABCDEF0ULL, 0x0FEDCBA987654321ULL),
                           make_u128(0x123456789ABCDEF0ULL, 0x0FEDCBA987654321ULL)},
        {"complementary", make_u128(0x123456789ABCDEF0ULL, 0x0FEDCBA987654321ULL),
                          make_u128(~0x123456789ABCDEF0ULL, ~0x0FEDCBA987654321ULL)},
        {"high_bits", make_u128(0x8000000000000001ULL, 0x8000000000000001ULL),
                      make_u128(0xFFFFFFFF00000000ULL, 0x00000000FFFFFFFFULL)}
    }};

    unsigned failures = 0;

    for (const auto& test : cases) {
        const u128 and_ref = spu_and_ref(test.a, test.b);
        const u128 or_ref  = spu_or_ref(test.a, test.b);
        const u128 xor_ref = spu_xor_ref(test.a, test.b);

        const u128 results[] = {
            spu_and(test.a, test.b),
            spu_or(test.a, test.b),
            spu_xor(test.a, test.b),
            spu_andc(test.a, test.b),
            spu_nand(test.a, test.b),
            spu_nor(test.a, test.b),
            spu_orc(test.a, test.b)
        };

        const u128 expected[] = {
            and_ref,
            or_ref,
            xor_ref,
            expected_andc(test.a, test.b),
            expected_nand(test.a, test.b),
            expected_nor(test.a, test.b),
            expected_orc(test.a, test.b)
        };

        const char* names[] = {
            "and", "or", "xor", "andc", "nand", "nor", "orc"
        };

        for (unsigned i = 0; i < 7; ++i) {
            if (!equal_u128(results[i], expected[i])) {
                std::printf("FAIL: %s / %s\n", test.name, names[i]);
                ++failures;
            }
        }
    }

    if (failures) {
        std::printf("\n%u failure(s).\n", failures);
        return 1;
    }

    std::printf("All 7 logical operations passed (%zu test cases).\n",
                cases.size());
    return 0;
}

#pragma once

#include "cell2xenon/elf/elf_reader.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace cell2xenon::elf {

struct ResolvedFunction {
    std::string name;
    uint64_t symbol_address{};
    uint64_t code_address{};
    uint64_t toc_address{};
    uint64_t environment{};
    uint64_t size{};
};

Result<std::vector<ResolvedFunction>> resolve_elfv1_functions(
    const ElfImage& image
);

} // namespace cell2xenon::elf

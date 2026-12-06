#include "cell2xenon/elf/symbol_resolver.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

using namespace cell2xenon::elf;

namespace {

void put16(std::vector<uint8_t>& bytes, size_t offset, uint16_t value) {
    bytes[offset] = static_cast<uint8_t>(value >> 8);
    bytes[offset + 1] = static_cast<uint8_t>(value);
}

void put32(std::vector<uint8_t>& bytes, size_t offset, uint32_t value) {
    bytes[offset] = static_cast<uint8_t>(value >> 24);
    bytes[offset + 1] = static_cast<uint8_t>(value >> 16);
    bytes[offset + 2] = static_cast<uint8_t>(value >> 8);
    bytes[offset + 3] = static_cast<uint8_t>(value);
}

void put64(std::vector<uint8_t>& bytes, size_t offset, uint64_t value) {
    put32(bytes, offset, static_cast<uint32_t>(value >> 32));
    put32(bytes, offset + 4, static_cast<uint32_t>(value));
}

void write_section(
    std::vector<uint8_t>& bytes,
    size_t offset,
    uint32_t name,
    uint32_t type,
    uint64_t flags,
    uint64_t address,
    uint64_t file_offset,
    uint64_t size,
    uint32_t link,
    uint32_t info,
    uint64_t alignment,
    uint64_t entry_size
) {
    put32(bytes, offset, name);
    put32(bytes, offset + 4, type);
    put64(bytes, offset + 8, flags);
    put64(bytes, offset + 16, address);
    put64(bytes, offset + 24, file_offset);
    put64(bytes, offset + 32, size);
    put32(bytes, offset + 40, link);
    put32(bytes, offset + 44, info);
    put64(bytes, offset + 48, alignment);
    put64(bytes, offset + 56, entry_size);
}

std::vector<uint8_t> make_elf_with_function() {
    constexpr size_t header_offset = 0;
    constexpr size_t opd_offset = 64;
    constexpr size_t symbol_table_offset = 88;
    constexpr size_t string_table_offset = 136;

    const std::string strings("\0test_func\0", 11);
    constexpr char section_names_data[] =
        "\0.opd\0.symtab\0.strtab\0.shstrtab\0";
    const std::string section_names(
        section_names_data,
        sizeof(section_names_data) - 1
    );

    const size_t section_names_offset =
        string_table_offset + strings.size();
    const size_t section_headers_offset =
        section_names_offset + section_names.size();
    const size_t file_size = section_headers_offset + 5 * 64;

    std::vector<uint8_t> bytes(file_size, 0);

    bytes[0] = 0x7F;
    bytes[1] = 'E';
    bytes[2] = 'L';
    bytes[3] = 'F';
    bytes[4] = 2;
    bytes[5] = 2;
    bytes[6] = 1;

    put16(bytes, 16, 2);
    put16(bytes, 18, 21);
    put32(bytes, 20, 1);
    put64(bytes, 24, 0x2000);
    put64(bytes, 40, section_headers_offset);
    put16(bytes, 52, 64);
    put16(bytes, 58, 64);
    put16(bytes, 60, 5);
    put16(bytes, 62, 4);

    put64(bytes, opd_offset, 0x2000);
    put64(bytes, opd_offset + 8, 0x3000);
    put64(bytes, opd_offset + 16, 0);

    put32(bytes, symbol_table_offset + 24, 1);
    bytes[symbol_table_offset + 28] = 0x12;
    put16(bytes, symbol_table_offset + 30, 1);
    put64(bytes, symbol_table_offset + 32, 0x1000);
    put64(bytes, symbol_table_offset + 40, 16);

    for (size_t i = 0; i < strings.size(); ++i) {
        bytes[string_table_offset + i] =
            static_cast<uint8_t>(strings[i]);
    }

    for (size_t i = 0; i < section_names.size(); ++i) {
        bytes[section_names_offset + i] =
            static_cast<uint8_t>(section_names[i]);
    }

    write_section(
        bytes, section_headers_offset + 64,
        1, 1, 0, 0x1000, opd_offset, 24, 0, 0, 8, 0
    );
    write_section(
        bytes, section_headers_offset + 128,
        6, 2, 0, 0, symbol_table_offset, 48, 3, 1, 8, 24
    );
    write_section(
        bytes, section_headers_offset + 192,
        14, 3, 0, 0, string_table_offset, strings.size(), 0, 0, 1, 0
    );
    write_section(
        bytes, section_headers_offset + 256,
        22, 3, 0, 0, section_names_offset, section_names.size(), 0, 0, 1, 0
    );

    return bytes;
}

} // namespace

int main() {
    const auto bytes = make_elf_with_function();
    const auto parsed = ElfImage::parse(bytes);
    assert(parsed);

    const auto resolved = resolve_elfv1_functions(*parsed.value);
    assert(resolved);
    assert(resolved.value->size() == 1);

    const auto& function = resolved.value->front();
    assert(function.name == "test_func");
    assert(function.symbol_address == 0x1000);
    assert(function.code_address == 0x2000);
    assert(function.toc_address == 0x3000);
    assert(function.environment == 0);
    assert(function.size == 16);

    return 0;
}

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace cell2xenon::elf {

enum class ErrorCode {
    InvalidMagic,
    UnsupportedClass,
    UnsupportedEndian,
    UnsupportedVersion,
    Truncated,
    InvalidHeader,
    InvalidEntrySize,
    OutOfBounds,
    InvalidStringTable,
    InvalidSymbolTable,
    InvalidOpd
};

struct Error {
    ErrorCode code{};
    std::string message;
};

template <typename T>
struct Result {
    std::optional<T> value;
    std::optional<Error> error;

    explicit operator bool() const noexcept { return value.has_value(); }
};

enum class ElfType : uint16_t {
    None = 0, Relocatable = 1, Executable = 2, Shared = 3, Core = 4
};

enum class OpdFormat {
    Compact32 = 8,       // {u32 code, u32 TOC}
    ElfV1Pair64 = 16,    // {u64 code, u64 TOC}
    ElfV1Descriptor64 = 24 // {u64 code, u64 TOC, u64 environment}
};

struct ElfHeader {
    ElfType type{};
    uint16_t machine{};
    uint32_t version{};
    uint64_t entry{};
    uint64_t program_header_offset{};
    uint64_t section_header_offset{};
    uint32_t flags{};
    uint16_t header_size{};
    uint16_t program_header_entry_size{};
    uint16_t program_header_count{};
    uint16_t section_header_entry_size{};
    uint16_t section_header_count{};
    uint16_t section_name_table_index{};
};

struct ProgramHeader {
    uint32_t type{};
    uint32_t flags{};
    uint64_t file_offset{};
    uint64_t virtual_address{};
    uint64_t physical_address{};
    uint64_t file_size{};
    uint64_t memory_size{};
    uint64_t alignment{};
};

struct SectionHeader {
    uint32_t name_offset{};
    uint32_t type{};
    uint64_t flags{};
    uint64_t address{};
    uint64_t file_offset{};
    uint64_t size{};
    uint32_t link{};
    uint32_t info{};
    uint64_t alignment{};
    uint64_t entry_size{};
    std::string name;
};

struct Symbol {
    std::string name;
    uint8_t info{};
    uint8_t other{};
    uint16_t section_index{};
    uint64_t value{};
    uint64_t size{};
};

struct OpdEntry {
    uint64_t code{};
    uint64_t toc{};
    uint64_t environment{};
};

class ElfImage {
public:
    static Result<ElfImage> parse(std::span<const uint8_t> bytes);

    const ElfHeader& header() const noexcept { return header_; }
    const std::vector<ProgramHeader>& program_headers() const noexcept { return program_headers_; }
    const std::vector<SectionHeader>& sections() const noexcept { return sections_; }
    const std::vector<Symbol>& symbols() const noexcept { return symbols_; }
    const std::vector<uint8_t>& bytes() const noexcept { return bytes_; }

    const SectionHeader* find_section(const std::string& name) const noexcept;
    Result<std::vector<OpdEntry>> parse_opd(
        const SectionHeader& section,
        OpdFormat format
    ) const;

private:
    std::vector<uint8_t> bytes_;
    ElfHeader header_{};
    std::vector<ProgramHeader> program_headers_;
    std::vector<SectionHeader> sections_;
    std::vector<Symbol> symbols_;
};

} // namespace cell2xenon::elf

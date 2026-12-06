#include "cell2xenon/elf/elf_reader.hpp"

#include <algorithm>
#include <limits>

namespace cell2xenon::elf {
namespace {

constexpr size_t ELF_HEADER_SIZE = 64;
constexpr size_t PROGRAM_HEADER_SIZE = 56;
constexpr size_t SECTION_HEADER_SIZE = 64;
constexpr size_t SYMBOL_SIZE = 24;
constexpr uint8_t ELFCLASS64 = 2;
constexpr uint8_t ELFDATA2MSB = 2;
constexpr uint32_t SHT_SYMTAB = 2;
constexpr uint32_t SHT_STRTAB = 3;
constexpr uint32_t SHT_DYNSYM = 11;
constexpr uint32_t SHN_UNDEF = 0;

uint16_t be16(std::span<const uint8_t> b, size_t o) {
    return static_cast<uint16_t>((uint16_t(b[o]) << 8) | b[o + 1]);
}
uint32_t be32(std::span<const uint8_t> b, size_t o) {
    return (uint32_t(b[o]) << 24) | (uint32_t(b[o + 1]) << 16)
         | (uint32_t(b[o + 2]) << 8) | uint32_t(b[o + 3]);
}
uint64_t be64(std::span<const uint8_t> b, size_t o) {
    return (uint64_t(be32(b, o)) << 32) | be32(b, o + 4);
}

bool range_ok(size_t total, uint64_t offset, uint64_t size) {
    return offset <= total && size <= uint64_t(total) - offset;
}

Error fail(ErrorCode code, std::string message) {
    return Error{code, std::move(message)};
}

std::string read_string(std::span<const uint8_t> data, uint32_t offset) {
    if (offset >= data.size()) return {};
    size_t end = offset;
    while (end < data.size() && data[end] != 0) ++end;
    if (end == data.size()) return {};
    return std::string(reinterpret_cast<const char*>(data.data() + offset), end - offset);
}

} // namespace

Result<ElfImage> ElfImage::parse(std::span<const uint8_t> input) {
    auto error = [](ErrorCode c, std::string m) -> Result<ElfImage> {
        return {.value = std::nullopt, .error = fail(c, std::move(m))};
    };

    if (input.size() < ELF_HEADER_SIZE)
        return error(ErrorCode::Truncated, "ELF header is truncated");
    if (input[0] != 0x7F || input[1] != 'E' || input[2] != 'L' || input[3] != 'F')
        return error(ErrorCode::InvalidMagic, "Invalid ELF magic");
    if (input[4] != ELFCLASS64)
        return error(ErrorCode::UnsupportedClass, "Only ELFCLASS64 is supported");
    if (input[5] != ELFDATA2MSB)
        return error(ErrorCode::UnsupportedEndian, "Only big-endian ELF is supported");
    if (input[6] != 1)
        return error(ErrorCode::UnsupportedVersion, "Unsupported ELF identification version");

    ElfImage image;
    image.bytes_.assign(input.begin(), input.end());
    const auto b = std::span<const uint8_t>(image.bytes_);
    auto& h = image.header_;
    h.type = static_cast<ElfType>(be16(b, 16));
    h.machine = be16(b, 18);
    h.version = be32(b, 20);
    h.entry = be64(b, 24);
    h.program_header_offset = be64(b, 32);
    h.section_header_offset = be64(b, 40);
    h.flags = be32(b, 48);
    h.header_size = be16(b, 52);
    h.program_header_entry_size = be16(b, 54);
    h.program_header_count = be16(b, 56);
    h.section_header_entry_size = be16(b, 58);
    h.section_header_count = be16(b, 60);
    h.section_name_table_index = be16(b, 62);

    if (h.header_size < ELF_HEADER_SIZE || h.version != 1)
        return error(ErrorCode::InvalidHeader, "Invalid ELF header size or version");
    if (h.program_header_count && h.program_header_entry_size < PROGRAM_HEADER_SIZE)
        return error(ErrorCode::InvalidEntrySize, "Program header entries are smaller than ELF64 headers");
    if (h.section_header_count && h.section_header_entry_size < SECTION_HEADER_SIZE)
        return error(ErrorCode::InvalidEntrySize, "Section header entries are smaller than ELF64 headers");
    if (!range_ok(b.size(), h.program_header_offset,
                  uint64_t(h.program_header_entry_size) * h.program_header_count))
        return error(ErrorCode::OutOfBounds, "Program header table exceeds file bounds");
    if (!range_ok(b.size(), h.section_header_offset,
                  uint64_t(h.section_header_entry_size) * h.section_header_count))
        return error(ErrorCode::OutOfBounds, "Section header table exceeds file bounds");

    for (uint16_t i = 0; i < h.program_header_count; ++i) {
        const size_t o = static_cast<size_t>(h.program_header_offset) + size_t(i) * h.program_header_entry_size;
        image.program_headers_.push_back({
            be32(b,o), be32(b,o+4), be64(b,o+8), be64(b,o+16),
            be64(b,o+24), be64(b,o+32), be64(b,o+40), be64(b,o+48)
        });
        const auto& p = image.program_headers_.back();
        if (p.file_size && !range_ok(b.size(), p.file_offset, p.file_size))
            return error(ErrorCode::OutOfBounds, "Program segment exceeds file bounds");
    }

    for (uint16_t i = 0; i < h.section_header_count; ++i) {
        const size_t o = static_cast<size_t>(h.section_header_offset) + size_t(i) * h.section_header_entry_size;
        SectionHeader s{
            be32(b,o), be32(b,o+4), be64(b,o+8), be64(b,o+16),
            be64(b,o+24), be64(b,o+32), be32(b,o+40), be32(b,o+44),
            be64(b,o+48), be64(b,o+56), {}
        };
        if (s.type != 8 && s.size && !range_ok(b.size(), s.file_offset, s.size))
            return error(ErrorCode::OutOfBounds, "Section exceeds file bounds");
        image.sections_.push_back(std::move(s));
    }

    if (h.section_name_table_index != SHN_UNDEF) {
        if (h.section_name_table_index >= image.sections_.size())
            return error(ErrorCode::InvalidStringTable, "Section-name string table index is invalid");
        const auto& names = image.sections_[h.section_name_table_index];
        if (names.type != SHT_STRTAB || !range_ok(b.size(), names.file_offset, names.size))
            return error(ErrorCode::InvalidStringTable, "Invalid section-name string table");
        const auto table = b.subspan(static_cast<size_t>(names.file_offset), static_cast<size_t>(names.size));
        for (auto& s : image.sections_) {
            if (s.name_offset >= table.size() && s.name_offset != 0)
                return error(ErrorCode::InvalidStringTable, "Section name offset is out of bounds");
            s.name = read_string(table, s.name_offset);
        }
    }

    for (const auto& section : image.sections_) {
        if (section.type != SHT_SYMTAB && section.type != SHT_DYNSYM) continue;
        if (section.entry_size < SYMBOL_SIZE || section.entry_size == 0
            || section.size % section.entry_size != 0
            || section.link >= image.sections_.size())
            return error(ErrorCode::InvalidSymbolTable, "Malformed ELF symbol table");
        const auto& strings = image.sections_[section.link];
        if (strings.type != SHT_STRTAB)
            return error(ErrorCode::InvalidSymbolTable, "Symbol table does not link to a string table");
        const auto string_data = b.subspan(static_cast<size_t>(strings.file_offset), static_cast<size_t>(strings.size));
        const size_t count = static_cast<size_t>(section.size / section.entry_size);
        for (size_t i = 0; i < count; ++i) {
            const size_t o = static_cast<size_t>(section.file_offset + i * section.entry_size);
            const uint32_t name = be32(b,o);
            image.symbols_.push_back({
                read_string(string_data, name), b[o+4], b[o+5], be16(b,o+6),
                be64(b,o+8), be64(b,o+16)
            });
        }
    }

    return {.value = std::move(image), .error = std::nullopt};
}

const SectionHeader* ElfImage::find_section(const std::string& name) const noexcept {
    const auto it = std::find_if(sections_.begin(), sections_.end(),
        [&](const SectionHeader& s) { return s.name == name; });
    return it == sections_.end() ? nullptr : &*it;
}

Result<std::vector<OpdEntry>> ElfImage::parse_opd(
    const SectionHeader& section, OpdFormat format) const {
    const size_t stride = static_cast<size_t>(format);
    if (stride != 8 && stride != 16 && stride != 24)
        return {.value=std::nullopt, .error=fail(ErrorCode::InvalidOpd, "Unsupported OPD record size")};
    if (section.type == 8 || !range_ok(bytes_.size(), section.file_offset, section.size)
        || section.size % stride != 0)
        return {.value=std::nullopt, .error=fail(ErrorCode::InvalidOpd, "OPD section size or bounds are invalid")};

    const auto b = std::span<const uint8_t>(bytes_);
    std::vector<OpdEntry> entries;
    for (uint64_t offset = 0; offset < section.size; offset += stride) {
        const size_t o = static_cast<size_t>(section.file_offset + offset);
        OpdEntry e{};
        if (format == OpdFormat::Compact32) {
            e.code = be32(b,o);
            e.toc = be32(b,o+4);
        } else {
            e.code = be64(b,o);
            e.toc = be64(b,o+8);
            if (format == OpdFormat::ElfV1Descriptor64)
                e.environment = be64(b,o+16);
        }
        entries.push_back(e);
    }
    return {.value=std::move(entries), .error=std::nullopt};
}

} // namespace cell2xenon::elf

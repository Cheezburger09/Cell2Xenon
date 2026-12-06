#include "cell2xenon/elf/symbol_resolver.hpp"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace cell2xenon::elf {
namespace {

constexpr uint8_t STT_FUNC = 2;
constexpr size_t ELF_V1_DESCRIPTOR_SIZE = 24;

Result<std::vector<ResolvedFunction>> resolver_error(
    ErrorCode code,
    std::string message
) {
    return {
        .value = std::nullopt,
        .error = Error{code, std::move(message)}
    };
}

} // namespace

Result<std::vector<ResolvedFunction>> resolve_elfv1_functions(
    const ElfImage& image
) {
    const auto* opd = image.find_section(".opd");
    if (opd == nullptr) {
        return resolver_error(
            ErrorCode::InvalidOpd,
            "ELF image does not contain an .opd section"
        );
    }

    size_t opd_section_index = image.sections().size();
    for (size_t i = 0; i < image.sections().size(); ++i) {
        if (&image.sections()[i] == opd) {
            opd_section_index = i;
            break;
        }
    }

    if (opd_section_index >= image.sections().size()) {
        return resolver_error(
            ErrorCode::InvalidOpd,
            "Unable to determine the .opd section index"
        );
    }

    if (opd->type == 8 || opd->size % ELF_V1_DESCRIPTOR_SIZE != 0) {
        return resolver_error(
            ErrorCode::InvalidOpd,
            "The .opd section does not contain complete ELFv1 descriptors"
        );
    }

    auto descriptors = image.parse_opd(
        *opd,
        OpdFormat::ElfV1Descriptor64
    );
    if (!descriptors) {
        return {
            .value = std::nullopt,
            .error = descriptors.error
        };
    }

    std::vector<ResolvedFunction> functions;

    for (const auto& symbol : image.symbols()) {
        if ((symbol.info & 0x0F) != STT_FUNC) {
            continue;
        }

        if (symbol.section_index != opd_section_index) {
            continue;
        }

        if (symbol.value < opd->address) {
            return resolver_error(
                ErrorCode::InvalidOpd,
                "Function symbol points before the .opd section"
            );
        }

        const uint64_t descriptor_offset = symbol.value - opd->address;

        if (descriptor_offset % ELF_V1_DESCRIPTOR_SIZE != 0
            || descriptor_offset > opd->size
            || ELF_V1_DESCRIPTOR_SIZE > opd->size - descriptor_offset) {
            return resolver_error(
                ErrorCode::InvalidOpd,
                "Function symbol does not point to a valid ELFv1 descriptor"
            );
        }

        const uint64_t descriptor_index =
            descriptor_offset / ELF_V1_DESCRIPTOR_SIZE;

        if (descriptor_index >= descriptors.value->size()) {
            return resolver_error(
                ErrorCode::InvalidOpd,
                "Function descriptor index is out of bounds"
            );
        }

        const auto& descriptor =
            (*descriptors.value)[static_cast<size_t>(descriptor_index)];

        functions.push_back({
            symbol.name,
            symbol.value,
            descriptor.code,
            descriptor.toc,
            descriptor.environment,
            symbol.size
        });
    }

    return {
        .value = std::move(functions),
        .error = std::nullopt
    };
}

} // namespace cell2xenon::elf

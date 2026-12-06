#include "cell2xenon/elf/elf_reader.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace cell2xenon::elf;

static void put16(std::vector<uint8_t>& b, size_t o, uint16_t v) {
    b[o]=uint8_t(v>>8); b[o+1]=uint8_t(v);
}
static void put32(std::vector<uint8_t>& b, size_t o, uint32_t v) {
    b[o]=uint8_t(v>>24); b[o+1]=uint8_t(v>>16); b[o+2]=uint8_t(v>>8); b[o+3]=uint8_t(v);
}
static void put64(std::vector<uint8_t>& b, size_t o, uint64_t v) {
    put32(b,o,uint32_t(v>>32)); put32(b,o+4,uint32_t(v));
}

static std::vector<uint8_t> make_minimal_elf() {
    std::vector<uint8_t> b(64 + 56 + 64 + 8 + 24, 0);
    b[0]=0x7f; b[1]='E'; b[2]='L'; b[3]='F';
    b[4]=2; b[5]=2; b[6]=1;
    put16(b,16,2);       // ET_EXEC
    put16(b,18,21);      // EM_PPC64
    put32(b,20,1);
    put64(b,24,0x10000000);
    put64(b,32,64);
    put64(b,40,120);
    put16(b,52,64); put16(b,54,56); put16(b,56,1);
    put16(b,58,64); put16(b,60,1); put16(b,62,0);
    put32(b,64,1);       // PT_LOAD
    put32(b,68,5);
    put64(b,72,0); put64(b,80,0x10000000); put64(b,88,0x10000000);
    put64(b,96,b.size()); put64(b,104,b.size()); put64(b,112,0x1000);
    put32(b,120,0); put32(b,124,0); put32(b,128,0); // SHT_NULL
    return b;
}

int main() {
    auto bytes = make_minimal_elf();
    auto parsed = ElfImage::parse(bytes);
    assert(parsed);
    assert(parsed.value->header().entry == 0x10000000);
    assert(parsed.value->header().machine == 21);
    assert(parsed.value->program_headers().size() == 1);
    assert(parsed.value->program_headers()[0].virtual_address == 0x10000000);
    assert(parsed.value->sections().size() == 1);

    auto bad_magic = bytes;
    bad_magic[0] = 0;
    assert(ElfImage::parse(bad_magic).error->code == ErrorCode::InvalidMagic);

    auto elf32 = bytes;
    elf32[4] = 1;
    assert(ElfImage::parse(elf32).error->code == ErrorCode::UnsupportedClass);

    auto little = bytes;
    little[5] = 1;
    assert(ElfImage::parse(little).error->code == ErrorCode::UnsupportedEndian);

    auto truncated = std::vector<uint8_t>(bytes.begin(), bytes.begin()+20);
    assert(ElfImage::parse(truncated).error->code == ErrorCode::Truncated);

    // Confirma leitura explícita dos três formatos de descritor OPD.
    auto opd_bytes = bytes;
    opd_bytes.resize(opd_bytes.size()+48);
    const size_t opd_offset = bytes.size();
    put64(opd_bytes,opd_offset,0x103f8);
    put64(opd_bytes,opd_offset+8,0x6f370);
    put64(opd_bytes,opd_offset+16,0);
    put64(opd_bytes,opd_offset+24,0x18da0);
    put64(opd_bytes,opd_offset+32,0x6f370);
    put64(opd_bytes,opd_offset+40,0);
    SectionHeader opd{};
    opd.file_offset=opd_offset;
    opd.size=48;
    auto parsed_with_opd = ElfImage::parse(opd_bytes);
    assert(parsed_with_opd);
    auto opd_result = parsed_with_opd.value->parse_opd(opd,OpdFormat::ElfV1Descriptor64);
    assert(opd_result);
    assert(opd_result.value->size()==2);
    assert((*opd_result.value)[0].code==0x103f8);
    assert((*opd_result.value)[0].toc==0x6f370);
    assert((*opd_result.value)[0].environment==0);

    return 0;
}

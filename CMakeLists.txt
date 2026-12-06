cmake_minimum_required(VERSION 3.16)

project(Cell2Xenon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json REQUIRED)

add_executable(api_mapper
    src/translator/api_mapper.cpp
)

target_link_libraries(api_mapper
    PRIVATE nlohmann_json::nlohmann_json
)

add_library(cell2xenon_translator
    src/translator/xenon_emitter.cpp
)

target_include_directories(cell2xenon_translator
    PUBLIC include
)

enable_testing()

add_executable(xenon_emitter_test
    tests/translator/xenon_emitter_test.cpp
)

target_link_libraries(xenon_emitter_test
    PRIVATE cell2xenon_ppu_translator
)

add_test(
    NAME xenon_emitter_test
    COMMAND xenon_emitter_test
)


add_library(cell2xenon_ppu
    src/ppu/ppu_decoder.cpp
)

target_include_directories(cell2xenon_ppu
    PUBLIC include
)

add_executable(ppu_decoder_test
    tests/instructions/ppu_decoder_test.cpp
)

target_link_libraries(ppu_decoder_test
    PRIVATE cell2xenon_ppu
)

add_test(
    NAME ppu_decoder_test
    COMMAND ppu_decoder_test
)


add_library(cell2xenon_ppu_translator
    src/translator/ppu_to_xenon.cpp
)

target_include_directories(cell2xenon_ppu_translator
    PUBLIC include
)

target_link_libraries(cell2xenon_ppu_translator
    PUBLIC cell2xenon_translator cell2xenon_ppu
)

add_executable(ppu_to_xenon_test
    tests/translator/ppu_to_xenon_test.cpp
)

target_link_libraries(ppu_to_xenon_test
    PRIVATE cell2xenon_ppu_translator
)

add_test(
    NAME ppu_to_xenon_test
    COMMAND ppu_to_xenon_test
)

add_library(cell2xenon_elf
    src/elf/elf_reader.cpp
)

target_include_directories(cell2xenon_elf
    PUBLIC include
)

add_executable(elf_reader_test
    tests/elf/elf_reader_test.cpp
)

target_link_libraries(elf_reader_test
    PRIVATE cell2xenon_elf
)

add_test(
    NAME elf_reader_test
    COMMAND elf_reader_test
)

add_library(cell2xenon_symbol_resolver
    src/elf/symbol_resolver.cpp
)

target_include_directories(cell2xenon_symbol_resolver
    PUBLIC include
)

target_link_libraries(cell2xenon_symbol_resolver
    PUBLIC cell2xenon_elf
)

add_executable(symbol_resolver_test
    tests/elf/symbol_resolver_test.cpp
)

target_link_libraries(symbol_resolver_test
    PRIVATE cell2xenon_symbol_resolver
)

add_test(
    NAME symbol_resolver_test
    COMMAND symbol_resolver_test
)

// ---------------------------------------------------------------------------
// libhat.lib compatibility shim
//
// The prebuilt Libs\libhat\libhat.lib shipped with this repository was built
// with an older MSVC than the v145 toolset used here, so the linker rejects it
// (fatal error C1047). The library source is not part of the project, so the
// three symbols that MemoryUtil.cpp actually needs are re-implemented below.
// Behaviour is identical; pattern scanning simply uses the portable "Single"
// scanner (std::find + std::equal) instead of the SSE/AVX2 ones.
// ---------------------------------------------------------------------------

#include <libhat/process.hpp>
#include <libhat/scanner.hpp>

#include <Windows.h>

#include <cstring>
#include <span>
#include <string_view>

namespace hat::process {

std::span<std::byte> module::get_section_data(std::string_view name) const {
    auto base = reinterpret_cast<std::byte*>(this->baseAddress);
    if(base == nullptr)
        return {};

    auto dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if(dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
        return {};

    auto ntHeaders = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dosHeader->e_lfanew);
    if(ntHeaders->Signature != IMAGE_NT_SIGNATURE)
        return {};

    auto section = IMAGE_FIRST_SECTION(ntHeaders);
    for(unsigned i = 0; i < ntHeaders->FileHeader.NumberOfSections; ++i, ++section) {
        char sectionName[9] = {};
        std::memcpy(sectionName, section->Name, 8);
        if(name == sectionName)
            return {base + section->VirtualAddress, section->Misc.VirtualSize};
    }

    return {};
}

}  // namespace hat::process

// NOTE: 'module' is a contextual keyword in C++20, so the return type is fully
// qualified to keep the compiler from parsing this as a module-declaration.
hat::process::module hat::process::get_process_module() {
    return module(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
}

namespace hat::detail {

void scan_context::auto_resolve_scanner() {
    // The AVX/SSE aware resolver lived in libhat.lib; the portable resolver is
    // defined in scanner.hpp and produces the same results.
    this->scanner = resolve_scanner<scan_mode::Single>(*this);
}

}  // namespace hat::detail

#include "bul/modal/ModalInternal.h"

#include <unordered_map>
#include <utility>

#include <windows.h>

namespace bul::detail {

namespace {

/// Per-module themes, keyed by the module's HMODULE. Never destroyed: a consumer
/// module may unload after the library has stored its theme.
std::unordered_map<void*, Theme>& moduleThemes() {
    static auto* value = new std::unordered_map<void*, Theme>();
    return *value;
}

} // namespace

void* moduleOfAddress(void const* address) {
    if (address == nullptr) {
        return nullptr;
    }
    HMODULE module = nullptr;
    if (!::GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(address),
            &module
        )) {
        return nullptr;
    }
    return module;
}

void setThemeOfModule(void* module, Theme theme) { moduleThemes()[module] = std::move(theme); }

Theme themeOfModule(void* module) {
    auto const it = moduleThemes().find(module);
    return it == moduleThemes().end() ? Theme::neutral() : it->second;
}

} // namespace bul::detail

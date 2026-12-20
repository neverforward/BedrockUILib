#include "bul/WidgetRegistry.h"

#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace bul {

namespace {

struct Entry {
    std::string   name;
    WidgetFactory factory;
};

struct Table {
    std::mutex         mutex;
    std::vector<Entry> entries;
};

/// Never destroyed: a consumer mod can register or unregister while the library
/// is loaded, and a factory holds code from another module.
Table& table() {
    static auto* value = new Table();
    return *value;
}

} // namespace

bool registerWidget(std::string_view name, WidgetFactory factory) {
    if (name.empty() || !factory) {
        return false;
    }
    auto&                  registry = table();
    std::lock_guard const  guard{registry.mutex};
    for (auto const& entry : registry.entries) {
        if (entry.name == name) {
            return false;
        }
    }
    registry.entries.push_back(Entry{std::string{name}, std::move(factory)});
    return true;
}

bool unregisterWidget(std::string_view name) {
    auto&                 registry = table();
    std::lock_guard const guard{registry.mutex};
    for (auto it = registry.entries.begin(); it != registry.entries.end(); ++it) {
        if (it->name == name) {
            registry.entries.erase(it);
            return true;
        }
    }
    return false;
}

std::unique_ptr<Widget> createWidget(std::string_view name) {
    WidgetFactory factory;
    {
        auto&                 registry = table();
        std::lock_guard const guard{registry.mutex};
        for (auto const& entry : registry.entries) {
            if (entry.name == name) {
                factory = entry.factory;
                break;
            }
        }
    }
    // Run the factory outside the lock: building a widget may itself look in
    // the registry.
    return factory ? factory() : nullptr;
}

bool isWidgetRegistered(std::string_view name) {
    auto&                 registry = table();
    std::lock_guard const guard{registry.mutex};
    for (auto const& entry : registry.entries) {
        if (entry.name == name) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> registeredWidgets() {
    auto&                    registry = table();
    std::lock_guard const    guard{registry.mutex};
    std::vector<std::string> names;
    names.reserve(registry.entries.size());
    for (auto const& entry : registry.entries) {
        names.push_back(entry.name);
    }
    return names;
}

} // namespace bul

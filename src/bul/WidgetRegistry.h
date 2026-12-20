#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "bul/Export.h"
#include "bul/widget/Widget.h"

namespace bul {

/// Builds one instance of a registered widget type.
using WidgetFactory = std::function<std::unique_ptr<Widget>()>;

/// Registers a widget type under `name`, so a spec tree can create it by name:
/// `ui.custom("Gauge")`. A stylesheet rule selects it by the same string when the
/// widget's `typeName()` returns it: `sheet.type("Gauge")`.
///
/// Returns false when `name` is empty, `factory` is empty, or the name is
/// already registered; unregister it first to replace a factory.
[[nodiscard]] bool BUL_API registerWidget(std::string_view name, WidgetFactory factory);

/// Registers a default-constructible widget class:
/// ```cpp
/// bul::registerWidget<Gauge>("Gauge");
/// ```
template <class T>
[[nodiscard]] bool registerWidget(std::string_view name) {
    return registerWidget(name, [] { return std::unique_ptr<Widget>(std::make_unique<T>()); });
}

/// Removes a registration; false when `name` was not registered.
[[nodiscard]] bool BUL_API unregisterWidget(std::string_view name);

/// Builds one instance of the registered type; nullptr when `name` is unknown or
/// its factory returned nothing.
[[nodiscard]] BUL_API std::unique_ptr<Widget> createWidget(std::string_view name);

[[nodiscard]] bool BUL_API isWidgetRegistered(std::string_view name);

/// The registered names, in registration order.
[[nodiscard]] BUL_API std::vector<std::string> registeredWidgets();

} // namespace bul

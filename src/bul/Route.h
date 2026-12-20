#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Export.h"

namespace bul {

/// A route: the page path, the section inside it and the query parameters.
/// Routers take a Route as a value; there is no route-string parsing.
struct BUL_API Route {
    std::string                                      path{};
    std::string                                      section{};
    std::vector<std::pair<std::string, std::string>> query{};

    /// The first value of `key` in the query, or std::nullopt when absent.
    [[nodiscard]] std::optional<std::string> queryValue(std::string_view key) const;
    [[nodiscard]] bool                       hasQuery(std::string_view key) const;

    /// A readable spelling: `path`, then `#section`, then `?a=b&c=d`.
    [[nodiscard]] std::string toString() const;

    friend bool operator==(Route const&, Route const&) = default;
};

} // namespace bul

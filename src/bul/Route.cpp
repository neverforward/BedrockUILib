#include "bul/Route.h"

#include <cstddef>

namespace bul {

std::optional<std::string> Route::queryValue(std::string_view key) const {
    for (auto const& [name, value] : query) {
        if (name == key) {
            return value;
        }
    }
    return std::nullopt;
}

bool Route::hasQuery(std::string_view key) const { return queryValue(key).has_value(); }

std::string Route::toString() const {
    std::string out = path;
    if (!section.empty()) {
        out += '#';
        out += section;
    }
    for (std::size_t i = 0; i < query.size(); ++i) {
        out += i == 0 ? '?' : '&';
        out += query[i].first;
        out += '=';
        out += query[i].second;
    }
    return out;
}

} // namespace bul

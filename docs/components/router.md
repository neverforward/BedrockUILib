# Router

A container that shows one page at a time; `navigate(path, section, query)`
selects the page.

## Code demo

```cpp
#include "bul/Widget.h" // Router, Route and the widgets

auto router = std::make_unique<bul::Router>();
bul::Router* nav = router.get();

// Register pages; the factory receives the whole route.
router->page("home", [nav](bul::Route const& route) {
    auto page = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
    page->add(std::make_unique<bul::Label>("Home"));
    page->add(std::make_unique<bul::Button>("Audio", [nav] {
        nav->navigate("settings/audio", "volume", {{"tab", "2"}});
    }));
    return page;
});
router->page("settings/audio", [](bul::Route const& route) {
    return std::make_unique<bul::Label>(
        "Audio, tab " + route.queryValue("tab").value_or("1")
    );
});
router->fallback([](bul::Route const& route) {
    return std::make_unique<bul::Label>("No page: " + route.path);
});
router->onRouteChange([](bul::Route const& route) {
    // route.path, route.section, route.queryValue("a"), route.toString()
});

// path, section (may be empty) and query pairs; the swap happens next frame.
nav->navigate("settings/audio", "volume", {{"tab", "2"}});
nav->navigate("home");
```

## API

### Router

| Member | Meaning |
| --- | --- |
| `page(path, factory)` | Registers the page builder for a path (compared exactly); a later call replaces it. |
| `fallback(factory)` | The page used when the path is not registered. |
| `navigate(path, section, query)` | Switches pages from the path, an optional section and optional `{ {"key", "value"}, ... }` pairs; false when the path is unknown and there is no fallback. |
| `navigate(Route const&)` | The same with an already built `Route`. |
| `route()` / `currentPath()` | The route asked for last. |
| `currentPage()` | The page widget currently built. |
| `hasPage(path)` / `paths()` / `hasFallback()` | What is registered. |
| `onRouteChange(fn)` | Runs after the page is built, with the new route. |

### Route

| Member | Meaning |
| --- | --- |
| `path` | The page path. |
| `section` | The anchor inside the page. |
| `query` | The `key=value` pairs, in order. |
| `queryValue(key)` / `hasQuery(key)` | The first value as `std::optional<std::string>`, and whether the key is present. |
| `toString()` | A readable spelling `path#section?a=b` for display; nothing parses it back. |

### Widget hooks

`Router` is a container: `children()` is the current page, `measureContent` /
`layout` / `paintContent` delegate to it, and pointer, wheel, focus and overlays
are forwarded.

## Other

**Routes are values.** `navigate` takes the path, section and query directly;
nothing is parsed from a route string, and paths are compared exactly. A `Route`
is the value the page factory and `onRouteChange` receive, and
`navigate(Route const&)` accepts one back.

**When does the page change?** `navigate` records the route; the page is built and
swapped on the next measure or layout. A click handler can therefore call
`navigate` safely (the old page is not destroyed while its callback runs), and a
programmatic change shows on the next frame.

**Sections scroll scroll views.** A non-empty `section` looks for a widget whose
`id` is that text inside the new page, and scrolls its `ScrollView` ancestors so
the widget sits at the top of the viewport. The factory also receives
`route.section` if the page wants to react itself.

**Query values** reach the factory through `route.queryValue("key")`.

**Page swaps and the host.** After a page swap the host drops focus, hover and
pointer capture that pointed into the destroyed page, so nothing keeps using it.

## FAQ

**How do I link to another page from a button?** Capture the router and call
`navigate` in the button's `onClick`:

```cpp
auto* nav = router.get();
page->add(std::make_unique<bul::Button>("Audio", [nav] {
    nav->navigate("settings/audio", "volume", {{"tab", "2"}});
}));
```

**Why did `navigate` return false?** No page is registered for that path and no
fallback is set; the current route and page stay.

**What happens to the old page?** It is destroyed when the new page is built on
the next layout.

**Can a page navigate to itself?** Yes. `navigate` rebuilds the page, which is how
a page refreshes from new query values.

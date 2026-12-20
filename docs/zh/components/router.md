# 路由

一次只显示一个页面的容器；`navigate(path, section, query)` 选中要显示的页面。

## 代码演示

```cpp
#include "bul/Widget.h" // Router、Route 和各个控件

auto router = std::make_unique<bul::Router>();
bul::Router* nav = router.get();

// 注册页面；工厂会拿到整条路由。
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
    // route.path、route.section、route.queryValue("a")、route.toString()
});

// 路径、section（可为空）和查询键值对；下一帧真正换页。
nav->navigate("settings/audio", "volume", {{"tab", "2"}});
nav->navigate("home");
```

## API

### Router

| 成员 | 含义 |
| --- | --- |
| `page(path, factory)` | 为路径注册页面工厂（路径按完全相等比较）；再次注册同一路径会替换工厂。 |
| `fallback(factory)` | 路径未注册时显示的页面。 |
| `navigate(path, section, query)` | 按路径、可选 section 和可选 `{ {"key", "value"}, ... }` 对切换页面；路径未知且没有 fallback 时返回 false。 |
| `navigate(Route const&)` | 同上，传入已构造好的 `Route`。 |
| `route()` / `currentPath()` | 最近一次请求的路由。 |
| `currentPage()` | 当前已经构建好的页面控件。 |
| `hasPage(path)` / `paths()` / `hasFallback()` | 查看已注册的内容。 |
| `onRouteChange(fn)` | 页面构建并换上之后调用，参数是新路由。 |

### Route

| 成员 | 含义 |
| --- | --- |
| `path` | 页面路径。 |
| `section` | 页面内的锚点。 |
| `query` | 按顺序保存的 `key=value` 对。 |
| `queryValue(key)` / `hasQuery(key)` | 第一个值（`std::optional<std::string>`），以及是否存在该键。 |
| `toString()` | 供显示的写法 `path#section?a=b`；不会有地方把它解析回来。 |

### Widget 钩子

`Router` 是容器：`children()` 就是当前页面，`measureContent` / `layout` /
`paintContent` 都委托给它，指针、滚轮、焦点和弹出层也会转发。

## 其他

**路由是值。** `navigate` 直接接收路径、section 和查询；不做任何路由字符串解析，路径按完全相等比较。`Route` 是页面工厂和 `onRouteChange` 收到的值，`navigate(Route const&)` 也可以直接接一个。

**什么时候换页？** `navigate` 只是记下路由；新页面在下次测量或布局时构建并换上。因此点击回调里可以安全地调用 `navigate`（旧页面不会在回调执行期间被销毁），程序化调用则下一帧生效。

**section 会滚动滚动视图。** 非空的 `section` 会在新页面里找 `id` 等于该文本的控件，并把它的 `ScrollView` 祖先滚到让该控件出现在视口顶部。页面工厂也能拿到 `route.section` 自己处理。

**查询参数** 通过 `route.queryValue("key")` 交给工厂。

**换页与宿主。** 换页后宿主会清掉指向被销毁页面的焦点、悬停和指针捕获，不会有残留指针。

## FAQ

**怎么在按钮里跳到另一个页面？** 捕获 router，在按钮的 `onClick` 里调用 `navigate`：

```cpp
auto* nav = router.get();
page->add(std::make_unique<bul::Button>("Audio", [nav] {
    nav->navigate("settings/audio", "volume", {{"tab", "2"}});
}));
```

**为什么 `navigate` 返回 false？** 这个路径没有注册页面，也没有设置 fallback；当前路由和页面保持不变。

**旧页面会怎样？** 在下次布局构建新页面时被销毁。

**页面能跳到自己吗？** 可以，`navigate` 会重建页面，这是用新查询参数刷新页面的方式。

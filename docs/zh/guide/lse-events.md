# 事件

整条链里没有东西会回调插件：原生侧把玩家的操作排进队列，插件去轮询。这也是脚本引擎不碰渲染线程的原因——画帧的时候不会有脚本在跑。

## 轮询循环

在游戏线程的事件里轮询，`onTick` 是最常用的：

```js
mc.listen("onTick", () => {
  for (const event of ui.pollEvents()) {
    handle(event);
  }
});

function handle(event) {
  if (event.type === "click" && event.id === "ok") {
    ui.close();
  }
}
```

`ui.pollEvent()` 返回一个事件或 `null`；`ui.pollEvents()` 返回队列里的全部，可能为空。没有窗口时调用也安全。

## 事件形状

| `type` | 谁来报 | `id` | `text` | `value` |
| --- | --- | --- | --- | --- |
| `click` | `button`、任何带 `clickable: true` 的节点、`link`、`breadcrumb` 的链接项 | 控件（面包屑项用面包屑的 id） | - | 适用时是链接文本 / 面包屑项的 `value` |
| `change` | `input`、`select`、`radio`、`colorpicker`（字符串 `value`）；`checkbox`、`switch`（布尔 `value`）；`slider`（数字 `value`） | 控件 | - | 新值 |
| `select` | `navmenu` 的叶子项 | 菜单 | - | 项目 index；`path` 是 index 路径 |
| `submenu-open` / `submenu-close` | `navmenu` 的子菜单 | 菜单 | - | 子菜单 index；`path` 是 index 路径 |
| `submit` | 在 `input` 里回车 | 控件 | 文本 | - |
| `close` | 窗口没了：`ui.close()`、Esc，或宿主关闭了模态 | 根节点（有 id 时） | - | - |

没给 `id` 的控件也会拿到一个（`auto-1`、`auto-2`……），所以它总有身份可以上报；`ui.ids()` 会列出来。

```js
{ type: "click",  id: "ok" }
{ type: "change", id: "nick",  value: "Steve" }
{ type: "change", id: "remember", value: true }   // 复选框 / 开关
{ type: "change", id: "volume", value: 55 }       // slider
{ type: "change", id: "accent", value: "#59A9FFFF" } // colorpicker
{ type: "select", id: "menu", value: "work-1", path: ["work", "work-1"] } // navmenu
{ type: "submit", id: "nick",  text: "Steve" }
{ type: "close",  id: "" }
```

## 队列

事件是排队而不是推送的：队列最多 512 条，满了先丢最旧的，所以插件不轮询也不会把它撑爆。窗口关闭时队列清空。

不轮询不影响窗口本身，只是插件收不到输入。

## 常见写法

**每个控件一个分支。** 按 `id` 分发；对已不在窗口里的 id 调用命令会返回 `false`，过时的事件不会抛异常：

```js
function handle(event) {
  switch (event.id) {
    case "cancel": ui.close(); break;
    case "join":   join(ui.getValue("nick")); ui.close(); break;
  }
}
```

**一个模态询问。** 打开、轮询直到有答案、关闭：

```js
let answer = null;
ui.open({ root: { type: "row", gap: 8, children: [
  { type: "button", id: "yes", text: "是" },
  { type: "button", id: "no",  text: "否" }
]}});
mc.listen("onTick", () => {
  for (const event of ui.pollEvents()) {
    if (event.type === "click") answer = event.id === "yes";
    if (event.type === "close") ui.close();
  }
});
```

**边输入边校验。** 每次编辑都会报 `change`，插件可以随输入更新界面：

```js
if (event.type === "change" && event.id === "nick") {
  ui.setEnabled("join", event.value.trim().length >= 3);
}
```

## 线程

命令在宿主的树锁下执行，立即生效——下一帧就能看到。不要在游戏线程之外调用：像上面的循环那样，在游戏线程里既轮询也下命令。

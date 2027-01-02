# Events

Nothing in the chain calls into a plugin: the native side queues what the player
did, and the plugin polls it. That is also what keeps the script engine off the
render thread - a script never runs while a frame is being drawn.

## The loop

Poll from a game-thread event, `onTick` being the usual one:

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

`ui.pollEvent()` returns one event or `null`; `ui.pollEvents()` returns them all,
possibly none. Both are safe to call when no window is open.

## Shapes

| `type` | Emitted by | `id` | `text` | `value` |
| --- | --- | --- | --- | --- |
| `click` | a `button`, any node with `clickable: true`, a `link`, or a linked `breadcrumb` item | the widget (the breadcrumb for its items) | - | the link text / breadcrumb item `value` when applicable |
| `change` | `input`, `select`, `radio`, `colorpicker` (string `value`); `checkbox`, `switch` (boolean `value`); `slider` (number `value`) | the widget | - | the new value |
| `select` | a `navmenu` leaf item | the menu | - | the item index; `path` carries the index path |
| `submenu-open` / `submenu-close` | a `navmenu` submenu | the menu | - | the submenu index; `path` carries the index path |
| `submit` | Enter pressed in an `input` | the widget | the text | - |
| `close` | the window went away: `ui.close()`, Esc, or the host closing the modal | the root, when it has an id | - | - |

A widget with no `id` is given one (`auto-1`, `auto-2`, ...), so it still has an
identity to report; `ui.ids()` lists them all.

```js
{ type: "click",  id: "ok" }
{ type: "change", id: "nick",  value: "Steve" }
{ type: "change", id: "remember", value: true }   // checkbox / switch
{ type: "change", id: "volume", value: 55 }       // slider
{ type: "change", id: "accent", value: "#59A9FFFF" } // colorpicker
{ type: "select", id: "menu", value: "work-1", path: ["work", "work-1"] } // navmenu
{ type: "submit", id: "nick",  text: "Steve" }
{ type: "close",  id: "" }
```

## The queue

Events are queued, not delivered: the queue holds at most 512 and drops the
oldest first, so a plugin that stops polling cannot grow it for ever. It is
emptied when the window closes.

Polling is not required for the window to work - it only decides whether the
plugin hears about input.

## Patterns

**One handler per control.** Dispatch on `id`; a command on an id that is no
longer in the window answers `false`, so a stale event cannot throw:

```js
function handle(event) {
  switch (event.id) {
    case "cancel": ui.close(); break;
    case "join":   join(ui.getValue("nick")); ui.close(); break;
  }
}
```

**A modal question.** Open, poll until the answer, then close:

```js
let answer = null;
ui.open({ root: { type: "row", gap: 8, children: [
  { type: "button", id: "yes", text: "Yes" },
  { type: "button", id: "no",  text: "No" }
]}});
mc.listen("onTick", () => {
  for (const event of ui.pollEvents()) {
    if (event.type === "click") answer = event.id === "yes";
    if (event.type === "close") ui.close();
  }
});
```

**Keeping a form alive.** A `change` event is reported for every edit, so the
plugin can validate as the player types:

```js
if (event.type === "change" && event.id === "nick") {
  ui.setEnabled("join", event.value.trim().length >= 3);
}
```

## Threading

Commands run under the host's tree lock and take effect at once, but the frame is
what shows them. A call from a thread other than the game thread is not supported:
poll and command from the game thread, as the loop above does.

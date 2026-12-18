# Widget base

Every component derives from `Widget`, so the properties below exist everywhere.


From an LSE plugin (the `ui` import from [Scripting (LSE)](/guide/lse)) the common properties are plain keys on the node:

```js
ui.open({
  root: {
    type: "label",
    id: "title",
    className: "heading",
    style: { color: "#3B82F6", padding: 4 },
    width: 240
  }
});
```

## API

### Members

| Member | Meaning |
| --- | --- |
| `margin(all)` / `margin(h, v)` | Space kept outside the widget when a parent measures and lays it out. |
| `size()` / `width()` / `height()` | The laid-out size, in GUI units. |
| `fixedSize(w, h)` / `fixedWidth(w)` / `fixedHeight(h)` | Overrides the measured size; the widget's bounds are clamped to it even when the parent offers more. |
| `minSize(w, h)` / `maxSize(w, h)` | Bounds the measured content size (0 = no constraint). |
| `onClick(fn)` | Makes any widget clickable: a `Label` with a click handler becomes interactive, even though its kind has no action of its own. |
| `onFocus(fn)` / `onBlur(fn)` | Run when the host gives or takes keyboard focus. |
| `onHover(fn)` | `fn(bool entered)` when the pointer enters or leaves the widget. |
| `notifyClick` / `notifyFocus` / `notifyHover` | Host entry points: they run the widget's own reaction first, then the callback. |

## Other

Components override `measureContent(...)`; `measure(...)` applies the size
constraints and the margin, so every widget is sized through one path.

## FAQ

**How do I stop a parent from stretching a widget?** Give it `fixedSize(w, h)`, or
`fixedWidth(w)` / `fixedHeight(h)`: the measured size is overridden and the bounds
stay clamped even when the parent offers more.

**How do I make a `Label` clickable?** Attach `onClick(fn)`: a `Label` with a click
handler becomes interactive, even though its kind has no action of its own.

**What is the difference between `onClick` and `notifyClick`?** `notifyClick` is the
host entry point; it runs the widget's own reaction first and the callback after it.

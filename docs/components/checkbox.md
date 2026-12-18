# Checkbox

Collects several choices

## Code demo

```cpp
auto box = std::make_unique<bul::Checkbox>();
box->text("Accept terms");
box->onCheckedChange([](bool checked) { /* the new state */ });
field->control(std::move(box));
```

Or with a spec tree

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.checkbox("Accept terms", false, [](bul::Checkbox& box) {
        box.onCheckedChange([](bool checked) { /* the new state */ });
    });
});
```


Or use a script

```js
ui.open({ root: { type: "checkbox", id: "terms", text: "Accept terms", checked: false } });
```

## Preview

![Collects several choices](/components/checkbox.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `text(text)` | The inline label drawn right of the box (`Checkbox`'s enclosing label in Base UI). The field's own label, when there is one, is the group heading. |
| `checked(bool)` / `checked()` | The state. Setting it is programmatic and does not fire `onCheckedChange`. |
| `indeterminate(bool)` / `indeterminate()` | The mixed state (`data-indeterminate`): drawn as a dash instead of a tick. It is not a value of its own: clicking a mixed box ticks it and clears the flag. |
| `onCheckedChange(fn)` | Fires when a click or Space changes the state. |
| `readOnly(true)` | Focusable, but clicks and Space do not change the state. |
| `disabled(true)` | Not focusable; the `Field` can impose it too. |
| `invalid(true)` | Turns the box red: fully `Theme::invalid` when ticked, a red cast when not; the `Field` can impose it too. |

## Other

### Layout and appearance

The box is 11 units square (one line plus a border) and the widget is as tall as
the box. It has no border: unticked it is a raised surface square (lighter under the
pointer or keyboard focus), ticked or mixed it is the accent colour. The tick is
drawn as pixels, so it stays crisp at any GUI scale.

### Interaction

Space toggles while the checkbox has focus; a click anywhere in the widget (box or
label) toggles it.

## FAQ

**Does setting `checked()` fire `onCheckedChange`?** No: setting it is
programmatic, and the callback fires when a click or Space changes the state.

**What is `indeterminate`?** The mixed state, drawn as a dash instead of a tick.
It is not a value of its own: clicking a mixed box ticks it and clears the flag.

**What is the difference between `readOnly` and `disabled`?** A read-only box is
focusable but clicks and Space do not change the state; a disabled box is not
focusable at all.

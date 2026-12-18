# Switch

Toggles between two states

## Code demo

```cpp
auto switchWidget = std::make_unique<bul::Switch>();
switchWidget->text("Wi-Fi");
switchWidget->onCheckedChange([](bool value) { /* the new state */ });
field->control(std::move(switchWidget));
```

Or with a spec tree (the same switch):

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.toggle("Wi-Fi", false, [](bul::Switch& toggle) {
        toggle.onCheckedChange([](bool value) { /* the new state */ });
    });
});
```


Or use a script

```js
ui.open({ root: { type: "switch", id: "wifi", text: "Wi-Fi" } });
```

## Preview

![Toggles between two states](/components/switch.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `text(t)` | The inline label drawn right of the track. |
| `checked(b)` / `checked()` | The state. Setting it is programmatic and does not fire `onCheckedChange`. |
| `onCheckedChange(fn)` | Fires when a click or Space flips the state. |
| `readOnly(true)` | Focusable, but the state cannot change. |
| `disabled(true)` / `required(true)` / `invalid(true)` | The usual control states; the field can impose them too. |

## Other

### Behaviour

The track is 22 x 12 units and the thumb is a 10-unit pixel circle: it sits on
the left on the raised surface (`Theme::button`) and on the right on
`Theme::accent` once the switch is on. Space toggles while the switch has focus;
a click anywhere (track or label) flips it.

## FAQ

**Does setting `checked` fire `onCheckedChange`?** No. A click or Space flips
the state and fires it; setting the value from code is silent.

**How do I show a switch the user cannot change?** `readOnly(true)` leaves it
focusable while the state stays put.

**What does `invalid` look like?** It tints the off track red and paints the on
track in `Theme::invalid` itself.

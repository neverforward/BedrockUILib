# Slider

Picks a number in a range

## Code demo

```cpp
auto slider = std::make_unique<bul::Slider>();
slider->text("Mic Volume: 100%");
slider->minimum(0.f);
slider->maximum(100.f);
slider->step(1.f);
slider->value(100.f);
// The label is plain text; update it yourself if it should show the value.
auto* raw = slider.get();
slider->onValueChange([raw](float value) {
    raw->text("Mic Volume: " + raw->valueText() + "%");
});
field->control(std::move(slider));
```

Or with a spec tree (the same slider):

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.slider("Mic Volume: 100%", 100.f, [](bul::Slider& slider) {
        slider.maximum(100.f);
    });
});
```


Or use a script

```js
ui.open({ root: { type: "slider", id: "mic", text: "Mic Volume: 100%", min: 0, max: 100, step: 1, value: 100 } });
```

## Preview

![A slider with its label centred](/components/slider.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `text(t)` | The centred label, drawn as written. The slider does not fill in the value; update the label from `onValueChange` if it should show it. |
| `minimum(f)` / `maximum(f)` | The ends of the range, 0 and 100 by default. Setting one past the other moves the other end with it. |
| `step(f)` | Granularity; 0 makes the slider continuous. Default 1. |
| `value(f)` / `value()` | The value, clamped to the range and snapped to `step`. Setting it is programmatic and does not fire `onValueChange`. |
| `fraction()` | How far along the track the handle sits, 0 to 1. |
| `valueText()` | The value formatted for a label you build: `"42"`, `"0.5"`. Up to three decimals, trailing zeros trimmed. |
| `onValueChange(fn)` | Fires when a click, drag or key changes the value. |
| `readOnly(true)` | Focusable, but the player cannot change the value. |
| `disabled(true)` / `required(true)` / `invalid(true)` | The usual control states; the field can impose them too. |

## Other

### Layout and appearance

The track is 20 units tall and as wide as the column stretches it; a slider in a
row measures to its label plus 16 units of padding, at least 60. The handle is a
5-unit-wide bar inset one unit vertically; its left edge travels the track minus
its own width, so value `minimum` puts it at the left end and `maximum` at the
right. The label is drawn centred on the track and the handle is painted over it.

The track is a rounded raised surface (`Theme::button`, or `Theme::buttonHover`
under the pointer or keyboard focus) with a `Theme::panelBorder` edge. The handle
and label use `Theme::text`. A style or stylesheet `background-color`,
`border-color` and `color` replace those, as on the other controls.

### Interaction

A press anywhere on the track picks the value under the pointer and captures the
pointer, so dragging keeps updating until release; a drag outside the track
clamps to the ends. With focus, Left/Down and Right/Up move by one `step`,
Shift moves by ten steps, and Home/End jump to the ends. A continuous slider
(`step(0)`) uses 5% of its range for the arrow keys. `readOnly` keeps the slider
focusable and its keys consumed, but the value stays put.

An invalid slider gets a red cast and a red edge, like the switch.

## FAQ

**Does setting `value` fire `onValueChange`?** No. A click, drag or key changes
the value and fires it; setting the value from code is silent.

**How do I show "Mic Volume: 100%" in the label?** The label is plain text, so
build it yourself when the value changes:

```cpp
slider->onValueChange([raw = slider.get()](float value) {
    raw->text("Mic Volume: " + raw->valueText() + "%");
});
```

**Why does my continuous slider jump in fifths with the keyboard?** With
`step(0)` a key press moves 5% of the range; give the slider a `step` if you
want a fixed key increment.

# Grid

A grid of cells

## Code demo

```cpp
auto grid = std::make_unique<bul::Grid>(3); // three columns
grid->gap(6.f);
grid->add(std::make_unique<bul::Button>("One"));
grid->add(std::make_unique<bul::Button>("Two"));
grid->add(std::make_unique<bul::Button>("Three"));
```

Or with a spec tree

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.grid(
        3,
        [&] {
            ui.button("One", [] {});
            ui.button("Two", [] {});
            ui.button("Three", [] {});
        },
        [](bul::Grid& grid) { grid.gap(6.f); }
    );
});
```


Or use a script

```js
ui.open({
  root: {
    type: "grid",
    columns: 3,
    gap: 6,
    children: [
      { type: "button", text: "One" },
      { type: "button", text: "Two" },
      { type: "button", text: "Three" }
    ]
  }
});
```

## Preview

![A grid of cells](/components/gird.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `Grid(columns)` / `columns(n)` | Cells per row; the last row may be short. |
| `add(child)` | Appends a cell, row-major. |
| `gap(value)` | Space between cells; `< 0` (the default) uses `Theme::gap`. |
| `measureContent` | The widest child times the columns and the tallest times the rows, plus the gaps. |

## Other

### Layout

Under the hood: the layout then splits the bounds into `columns` equal cells and
stretches each child to its cell.

## FAQ

**How do I change the space between cells?** `gap(value)`; a negative value,
which is the default, falls back to `Theme::gap`.

**Can the last row be short?** Yes: `columns(n)` is the cells per row and the
last row may be short.

**How big does a grid measure?** The measured size takes the widest child times
the columns and the tallest times the rows, plus the gaps.

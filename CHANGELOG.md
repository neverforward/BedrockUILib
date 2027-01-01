# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

During 0.x only source compatibility is promised. Breaking changes are listed
under `### Changed`.

## [26.60.3] - 2027-01-01

### Added

- `Slider`: a horizontal slider in the shape of the game's own options slider,
  a rounded raised track with the label centred on it and a narrow light handle
  whose position is the value. The label is plain text drawn as written; a
  caller that wants the value in it updates the label from `onValueChange`
  (`valueText()` formats the number). The value is clamped and snapped to a
  `step`, click and drag
  pick the value under the pointer, and Left/Right/Up/Down, Home and End move it
  (Shift for ten steps); `onValueChange` fires only for player input. It carries
  the usual `disabled` / `readOnly` / `invalid` / `required` states, joins
  `spec::Slider` and the builder's `ui.slider(...)`, and has a page in both
  languages and a demo page (Mic Volume: 100%).
- `Image`: a picture from the game's resources, loaded by texture path (for
  example `textures/ui/heart`), or from a local image file whose extension is
  `.png`, `.jpg`, `.jpeg`, `.bmp` or `.tga` (decoded with stb_image from the xmake
  `stb` package, uploaded as a runtime texture on first paint and cached for the
  session).
  `fit` chooses `Contain` (the default, keep the aspect ratio centred), `Cover`
  (fill and crop to the bounds) or `Stretch` (fill both axes); `tint` multiplies
  the colours. The natural size is the picture's pixel size drawn as GUI units (a
  16 unit square when the canvas does not know the source); unknown textures and
  unreadable files draw nothing instead of the missing-texture placeholder. It
  joins `spec::Image` and the builder's `ui.image(source, configure)`.
- Custom widgets: inherit `Widget` (override `typeName`, `measureContent` and
  `paintContent`; optional hooks for pointer, keyboard, focus and popups) and
  register the class with `registerWidget<Gauge>("Gauge")` or a factory. The
  registry (`registerWidget`, `unregisterWidget`, `createWidget`,
  `isWidgetRegistered`, `registeredWidgets`) makes it creatable by name from a
  spec tree (`spec::custom(type)` and `spec::Builder::custom(type, configure)`);
  an unknown name adds nothing and no longer breaks a container. Style rules
  select the widget by the name `typeName()` returns. A Custom page in the demo
  shows a registered Gauge.
- Built-in widget classes are no longer `final`, so a custom widget can inherit
  one (`class StripedButton : public bul::Button`) and keep every base hook it
  does not override; a widget you wrote is inheritable in turn unless you mark it
  `final`. `Checkbox::text()` and `Switch::text()` gain getters like the other
  controls. The Custom page in the demo shows a Button subclass.
- 6 tests for the registry and 3 for widget inheritance (272 total).
- `Router`: a container that shows one page at a time, switched with
  `navigate(path, section, query)` (e.g.
  `navigate("settings/audio", "volume", {{"tab", "2"}})`) or
  `navigate(Route const&)`. `Router::page(path, factory)` registers page
  builders, pages are built and swapped on the next frame (so a click handler
  can navigate safely), `fallback(factory)` handles unknown paths and
  `onRouteChange(fn)` reports the new route. A section scrolls the nearest
  `ScrollView` to the widget with that `id`; the factory receives the route for
  query values. Paths are compared exactly and nothing is parsed from a route
  string. A Router page in the demo shows it. The modal host clears focus, hover
  and pointer capture that pointed into a page destroyed by a swap.
- 13 tests for routes and the router (285 total).
- `ScrollView` scrolls horizontally too: `scrollToX` / `scrollByX` / `offsetX` /
  `contentWidth` / `scrollableX`, Shift+wheel through the new `Widget::wheelX`,
  and a bottom bar that appears together with the vertical one whenever the
  content overflows that axis. Bars are plain 2-unit rectangles on a subtle track
  and take room from the content on their axis; the layout re-measures until the
  bars settle. 6 tests for horizontal scrolling (295 total).
- `Breadcrumb`: a trail of page names separated by a divider; the last item is
  the current page (muted, never clickable) and earlier items with a click
  handler are links (accent colour, hover highlight). `separator(...)` changes
  the divider, `onItemClick(index, fn)` attaches a handler, and it joins
  `spec::Breadcrumb` plus the builder's `ui.breadcrumb({...}, configure)`. A
  Breadcrumb page in the demo shows it.
- 6 tests for the breadcrumb (301 total).
- `Link`: a text-only link with an underline and a click handler; joins
  `spec::Link` and the builder's `ui.link(text, onClick, configure)`. A Link page
  in the demo shows it.
- 6 tests for the link and the alpha helper (307 total).
- `Composite`: a base class for controls made of other controls; it owns one
  child tree and forwards measure, layout, paint, input, the wheel and
  focus/overlays to it. `Breadcrumb` is now built as a horizontal row of link
  `Button`s (`Button::Type::Link`) and muted `Label` controls instead of drawing
  the trail itself, and `Link` gains `size(scale)`.
- 4 tests for Composite and 1 for editing a Breadcrumb from a link handler
  (312 total).
- `ColorPicker`: a swatch trigger that opens an overlay panel with a
  saturation/value square, a hue strip, an optional alpha strip, an editable hex
  field, predefine swatches and Clear / OK actions. It carries `value`,
  `clear`, `disabled`, `size` (Medium / Small / Mini), `showAlpha`,
  `colorFormat` (Hex / Rgb / Hsl / Hsv), `predefine`, `onChange`,
  `onActiveChange`, `clearText` / `confirmText` and `valueText()`, joins
  `spec::ColorPicker` and the builder's `ui.colorPicker(value, configure)`. A
  ColorPicker page in the demo shows it.
- 10 tests for the color picker (322 total).
- `MessageBox`: alert / confirm / prompt dialogs above the current window, with
  a title, wrapped message, icon type, close button, optional input with live
  validation, centered layout, and `callback` / `beforeClose` actions
  (`Confirm` / `Cancel` / `Close`). `showMessageBox`, `alert`, `confirm`,
  `prompt`, `messageBoxVisible` and `closeMessageBox` drive it; the modal host
  paints the box above everything and blocks the window underneath until it
  closes. A MessageBox page in the demo shows it.
- 10 tests for the message box (333 total).
- `NavMenu`: vertical lists and horizontal bars of items, groups and submenus.
  Vertical menus expand submenus inline; horizontal and collapsed vertical
  menus open submenus as overlay popups (hover or click trigger, nested popups),
  with `collapse`, background / text / active colours, `active`, `opened`,
  `uniqueOpened`, router mode, `open` / `close`, and `onSelect` / `onOpen` /
  `onClose` events. Joins `spec::NavMenu` and the builder's `ui.navMenu`.
- 12 tests for the navigation menu (345 total).
- `Tooltip`: a text bubble beside a control on hover, wrapping one trigger and
  forwarding pointer, keyboard and text input to it. Twelve placements with an
  arrow, `Dark` / `Light` effects, `offset`, `showArrow`, `openDelay`,
  `hideAfter`, `enterable`, `manual`, `disabled`, `visible` / `show` / `hide`,
  and a builder `ui.tooltip(triggerText, content, configure)`.
- 13 tests for the tooltip (359 total).
- `Tabs`: a tabbed container with `Default`, `Card` and `BorderCard` styles on
  any side (`Top` / `Right` / `Bottom` / `Left`), `stretch`, closeable tabs
  (`closable`, per-pane `closable`), addable / `editable` tabs with the auto
  `New Tab` pane, `defaultValue`, `beforeLeave`, `tabindex`, keyboard
  navigation, and `onTabClick` / `onTabChange` / `onTabRemove` / `onTabAdd` /
  `onEdit` events. Only the active pane is live; lazy panes build their content
  on first activation. Joins the builder's `ui.tabs(configure)`.
- 13 tests for the tabs (373 total).
- `Collapse`: a collapsible panel list with multi-open and `accordion` modes,
  `expandIconPosition` (`Left` / `Right`), `activeNames` / `setActiveNames`,
  `beforeCollapse`, `onChange`, items with `name`, `title`, `content`, custom
  `icon` text and `disabled`, keyboard navigation, and a builder
  `ui.collapse(configure)`. Expanded items mount their content widget; collapsed
  items detach it from the widget tree.
- 14 tests for the collapse (387 total).
- A hover-leave regression test for `Collapse` and `Tabs`: moving the pointer
  onto a non-interactive child in the content clears the header highlight (388
  total).
- `Collapse`: clicking a header no longer leaves a persistent focus highlight
  on the first item; the pointer click clears the focus highlight and moves the
  keyboard focus to the clicked header, and the highlight only returns when the
  keyboard is used (389 total).

### Changed

- `lip.toml` follows the current LeviLamina mod template: the client variant now
  depends on the bare `github.com/LiteLDev/LeviLamina` (`>26.60.6 <26.61.0`)
  instead of the old `#client` form, and the bug report form matches the
  template's fields.
- Documentation: the component sidebar and overview are grouped into Form
  controls, Display, Navigation & overlays and Layout & reference, matching the
  demo gallery's home page.
- `Grid`: measuring no longer adds the column gaps on top of the available width,
  so a grid that fills its space does not make a surrounding `ScrollView` scroll
  horizontally.
- `NavMenu`: hover popups now wait `hideDelay` (0.3 s by default) before closing,
  so the pointer can cross the gap between an item and its popup or nested
  submenu; `hideDelay(0)` closes at once.
- Frame rate: text widths are cached across frames instead of asking the
  engine's font metrics again each time, rounded corners draw with far fewer
  fills (small radii use one or two arc steps), and measure/layout resolve the
  stylesheet once per widget.

### Fixed

- CI: the build and release workflows drop any cached `prelink` / `bedrockdata`
  tool package and install the pinned pair again before building, so the link
  step still finds `prelink.exe` when the restored xmake package cache predates
  an upstream tool bump or holds a half-installed package. LeviLamina is pinned
  to `26.60.14` in `xmake.lua` so the matching tool versions are fixed.
- `setTheme` is per module now: each module has its own theme, and a window paints
  with the theme of the module that opened it, so one mod changing its theme no
  longer recolours another mod's window.
- Hover highlights no longer stick after the pointer leaves: the host's
  stale-pointer check now counts both parent links and the `children()` view, so a
  container that exposes only one of them keeps its widgets in the tree. 4 tests
  for `containsWidget` (289 total).
- `fill` now multiplies the colour's own alpha by the `alpha` argument in the game
  canvas instead of replacing it, so translucent fills (the Breadcrumb hover
  highlight, the scrollbar track) draw at the intended opacity.

## [26.60.2] - 2026-12-19

### Added

- `bul::editWindow` and `bul::queryWindow`: run a change or a read on the open
  window's tree under the host's own lock, so a consumer has a safe door instead of
  keeping a `Widget*` alive across threads and frames.
- `Button::text` / `Badge::text` accessors.
- Tests for the window-edit door (248 total).
- Docs: an LSE scripting section (overview, window reference, events, commands) in
  English and Chinese, pointing at the companion mod; the script document layer
  lives there, not here.
- Docs: every component page now shows the same widget three ways - the C++
  constructor, the spec builder, and the LSE document object.

## [26.60.1] - 2026-12-04

### Changed

- `Style` now holds style properties only. The palette tokens (`primary`,
  `button`, `input`, `accent`, `invalid`, `textMuted`, ...) left it and live on
  the `Theme` again; `color`, `backgroundColor`, `borderColor` and
  `accentColor` are the way to reach them from a widget or a rule.
- `backgroundHover` and `mutedColor` are gone: a hover colour is written as a
  `:hover` rule (`{"Button:hover", {.backgroundColor = ...}}`), and muted text
  is the theme's `textMuted` or a `color` rule on the component that draws it.
- `Style::text` is now `Style::color`; `Style::panel` and `Style::panelBorder`
  are now `Style::backgroundColor` and `Style::borderColor` (source-breaking).
- `Theme::padding` is now `std::optional<Insets>` and means container padding,
  none by default; the modal window frame padding moved to
  `Theme::windowPadding`.
- `Widget::measure` resolves the widget's style before measuring, so a styled
  padding, font size, margin or size takes part in layout.

- `Button` gained `type`, `size` and `disabled`; `Stack` gained a stretch factor.
- The demo is a gallery: a home page routes to one page per component.
- Modal code split into widget / gfx / modal modules; `Modal.cpp` is the facade.

### Added

- A style layer on `Style`: `color`, `backgroundColor`, `borderColor`,
  `borderWidth`, `padding`, `gap`, `fontSize`, plus the box and text set:
  `margin`, `width` / `height`, `min-*` / `max-*`, `text-align` and
  `line-height`. `Stack` and `Grid` honour `padding` and `gap`; `Button`,
  `Input`, `Badge` and `Select` honour the surface, border and text properties;
  `Label` honours `text-align` and `line-height`; every widget honours `margin`
  and the size properties, and size-affecting properties change the measured
  size too.
- A fluent selector API for rules: `.type("Label")`, `.type<bul::Label>()`,
  `.className(...)`, `.id(...)`, `.any()`, the combinators `.child()`,
  `.adjacent()` and `.sibling()`, attribute selectors with every operator,
  pseudo classes through one `pseudo(name, argument)` call, and `set(Style)` to
  finish. `Widget::attr(...)` adds attributes (with `type`, `class` and `id`
  answered automatically); widgets now know their parent and children, so
  descendant, child and sibling selectors and the structural pseudo classes can
  match.
- `Selector::parse` / `parseList` read the same selectors as style text, including
  comma-separated lists.
- `Length` with the units `px`, `em`, `ex`, `%`, `cm`, `mm`, `in`, `pt` and
  `pc`, and the matching literals (`14_px`, `1.5_em`, `2_ex`, `50_pct`, `1_in`,
  `12_pt`, ...). `Style::fontSize`, `gap` and `borderWidth` take a `Length`,
  `Padding` gives `padding` one length per side, and the relative units resolve
  against the new `Theme::fontSize` (9 GUI units).
- Text and box properties: `visibility` (hidden keeps the space),
  `text-transform` (uppercase / lowercase / capitalize), `white-space` (wrap or
  not), `vertical-align` and `text-align` / `line-height` on text blocks.
- `display: none` drops a widget from the layout (`Stack` and `Grid` skip it
  entirely), `opacity` paints the subtree through an alpha-multiplying canvas,
  `border-radius` rounds surfaces and borders by drawing the corners row by row,
  and `letter-spacing` widens and spreads the glyph positions.
- The demo gallery's Style page holds it all: theme presets, inline styles and a
  stylesheet written with the fluent selectors, showing the box, text and state
  properties on real components, with Apply / Clear rules.
- The demo gallery also has Badge (four variants, a badge inside a field label, a
  style rule on it) and Field (vertical, horizontal, badge label, required,
  invalid, disabled and a checkbox control).
- Text styling through the game's own format codes: `font-weight: bold` draws the
  run as `§l...§r`, `font-style: italic` as `§o...§r`, and the new `obfuscated`
  property as `§k...§r`. A `FormatCanvas` wraps every string a styled widget or
  container paints, so components do not carry the codes.
- 34 tests for selectors, attributes, pseudo classes, lengths and the style
  properties (248 total).
- Docs: every component page follows one shape (code demo, preview image, API,
  FAQ last, and notes only where the code cannot show the behaviour), the
  components navigation has an English counterpart, and `Button` has a page.

- xmake project skeleton (clang-cl, `--tests=y` gtest target), i18n files,
  client-only `lip.toml` package manifest, version header generated from `BUL_VERSION`.
- Pure model: `Geometry`, `Rgba`, `TextMetrics`, `Theme`, `TextEdit` (UTF-8 caret
  and selection).
- Widget tree: `Widget`, `Stack`, `Label`, `Button`, `Badge`, `Field`,
  `FieldLabel`, `FieldDescription`, `Input`.
- Input editing: focus and Tab order, editing keys, clipboard, IME text; the host
  claims the platform keyboard while a field has focus.
- Native file dialog for file inputs, `docs/components.md` and the gallery demo
  (F6 in `--tests=y` builds).
- Public C++ API exported for consumer mods (`BUL_API`): another mod includes the
  public headers and links `BedrockUILib.lib`.
- `Select`: a dropdown whose popup is painted above the tree by the host
  (`item`, `value` / `onValueChange`, `open` / `onOpenChange`).
- `Checkbox`: a box with an inline label (`checked` / `onCheckedChange`,
  `indeterminate`, `readOnly`).
- `Grid`: equal cells in N columns (row-major) and `Table`: cells on fixed and flexible `layout::Track` columns and rows; both are containers over the layout solver, and `Table` draws its outer border and separators by default (`border(false)` turns them off), with 4 units of cell padding inside each cell (`cellPadding(...)`, so text stays off the lines) and the separators running border to border; every row band is the same height.
- Spec trees reach parity with the widgets: `Stack` children take a `stretch` (`spec::weighted`, `Builder::add(w, stretch)`), `Common` carries `className` / `id`, and the nodes gained `Label::lineSpacing` / `elide`, `Input` file bits and `validator`, `Field` custom label/description nodes, `Select::open`, `ScrollView::wheelStep`; the builder gained `with(common)`, `table(configure)`, `fieldLabel` and `fieldDescription`.
- The builder chains: every call returns it, common properties (`margin`, `fixedSize`, `className`, `style`, `onClick`) apply to the widget added last, and `build()` closes a chain.
- `spec::Builder` can stand in for the widget API: every leaf and container takes a configure hook (a lambda over the real widget), `with(common)` applies the base properties, and `id(...)` + `find<T>()` return the built widget for runtime state changes.
- Widget classes own their spec mapping: every component has `apply(spec::X const&)`, and `spec::buildContent()` only constructs the widget and calls it.
- `spec::Builder`: the imperative spec-tree form (`build([](spec::Builder& ui) { ui.label(...); ui.row([&] { ui.button(...); }); })`) recommended for consumers; the struct nodes stay as the declarative alternative; Builder::add(...) and spec::factory(...) let any widget, custom included, join either form without a dedicated node.
- Spec nodes for every widget: `Grid`, `Table`, `FieldLabel` and `FieldDescription` join the existing `Label` / `Button` / `Badge` / `Input` / `Field` / `Stack` / `Select` / `Checkbox` / `Switch` / `RadioGroup`.
- `ScrollView`: a viewport over a taller content widget -- a `viewport(n)` height, programmatic `scrollTo` / `scrollBy` and wheel scrolling through the widget tree, and a draggable scrollbar (a press captures the pointer), a scrollbar solved by `layout::scrollThumb` and a `Canvas::pushClip` around the content (the game canvas maps it to the engine's clipping rectangle).
- `bul/Layout.h`: the layout solver -- `box` (row/column with grow, gap, padding and cross-axis align), `grid`, `table` (fixed and flexible tracks), `clampScroll` / `isVisible` / `scrollThumb` and the extent helpers; `Stack` now lays out through it.
- `StyleSheet`: style rules (`type` / `className` / `id` selectors, specificity) that colour whole components over the theme; an inline `Style` still wins.
- `Style`: per-widget colour overrides merged over the inherited `Theme` (inline style over the theme, inherited down the tree); the spec `Common` carries one.
- `bul::spec`: declarative trees (`spec::Stack`, `spec::Field`, ... built with `spec::build` / `spec::node`), sharing the `Widget` base properties.
- `Switch`: an on/off track with a thumb (`text`, `checked` / `onCheckedChange`, `readOnly`).
- `RadioGroup`: radio buttons with one choice (`add`, `value` /
  `onValueChange`, `readOnly`); arrow keys move the selection.
- `Label`: sizes, alignment, word wrap (spaces and CJK), line spacing, `maxLines` with an ellipsis, `maxWidth` and an explicit text colour.
- `Widget` base gained `fixedSize` / `minSize` / `maxSize`, the `size()` getters
  and the `onClick` / `onFocus` / `onBlur` / `onHover` handlers.
- Engine adapter (`Painter`, `GameCanvas`) and the modal host (`showModal`,
  `closeModal`, `modalVisible`, `setTheme`, `theme`).

### Fixed

- A rounded border no longer sticks half a pixel outside the straight sides: the
  corner arcs are sampled on a centre line of `radius - borderWidth / 2`.
- A bordered surface insets its fill by the border width, so the background no
  longer shows around the stroke at rounded corners.
- `Stack` and `Grid` paint their own `background-color`, border and radius when a
  style sets them, so a styled container looks like a box instead of being
  invisible.
- A `line-height` style now moves the painted lines, not only the measured
  block: the label advances with the same line height it measured with.
- `ScrollView`, `Grid` and `Widget::layout` resolve the widget's own style
  before using it, so a font size, padding or `em` size set on the component
  behaves the same in measure, layout and paint.
- `display: none` now also leaves the hit test and the focus order, so a widget
  hidden after its first layout no longer swallows clicks or takes Tab focus.

- Engine calls moved outside the host mutex; close watchdog; retired scene
  released a few frames later.
- Focus and the platform keyboard are released when the window closes.
- IME composition is applied as a delta stream (`0x08` backspace), so pinyin no
  longer piles up in front of the committed text.
- A field's width no longer depends on its value: it scrolls while focused and is
  cut with `...` otherwise.
- Weighted `Stack` children take their share of the leftover room, so columns
  cannot overflow the window.
- CJK text uses the field's own advance table: the caret stays on the glyph edge
  and the text inside the box.

### Removed

- Server variant assets.

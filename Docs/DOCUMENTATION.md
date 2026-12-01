# Shared Menu Widgets

**Shared Menu Widgets** is a set of menu controls for keyboard/mouse and gamepad games: buttons, sliders, option selectors, toggles, tab lists, a color picker, a key capture box and key icons. C++ handles interaction, focus and navigation, and your Widget Blueprints own the whole look.

Version 1.0.0 — supports Unreal Engine 5.8.

---

## Table of Contents

1. [Quick Start](#quick-start)
2. [Core Concepts](#core-concepts)
3. [Buttons](#buttons)
4. [Controls](#controls)
5. [Text](#text)
6. [Icons and Key Icons](#icons-and-key-icons)
7. [Project Settings Reference](#project-settings-reference)
8. [Content](#content)
9. [Troubleshooting](#troubleshooting)

---

## Quick Start

### Make a button

1. Create a Widget Blueprint whose parent is **Shared Button**.
2. In the designer, add a `Button` widget named **`Button`** (required). Optionally add a `Shared Text Block` named **`ButtonText`** for the label.
3. Style the Button with transparent brushes, then draw the look you want around or inside it (images, borders, materials).
4. Override **On Appearance State Changed** `(Highlighted, Pressed, Selected, Enabled)` and update your visuals from those four values.
5. Place the button in a menu, set its **Button Label**, and bind **On Clicked**.

Every composite control follows the same pattern: subclass it, name the required child widgets exactly as listed, and drive the look from its appearance event.

### Show key icons

1. Create a **Shared Key Icon Set** data asset for keyboard and mouse, and one per gamepad family you support.
2. Assign them in `Project Settings → Plugins → Shared Menu Widgets`.
3. Add a **Shared Key Icon** widget from the palette and set its **Key**.

---

## Core Concepts

**Blueprint owns the look.** No control has a style asset. Each one reports its state through a Blueprint event (`On Appearance State Changed`, plus control-specific events), and the Widget Blueprint decides what that looks like. One C++ class can therefore back very different designs.

**Named child widgets.** Composite controls find their parts by name, with `BindWidget`. A **required** part missing from the Blueprint is a compile error. An **optional** part can be left out.

**Silent code setters.** Functions such as `SetValue`, `SetSelectedIndex` or `SetColor` never broadcast change events; only player input does. You can sync a control from your data without it writing the value back, a common source of feedback loops with native widgets.

**Changed vs. committed.** Sliders and the color picker broadcast continuously while dragging (`On Value Changed`). Sliders also report when the player is done (`On Value Committed`), e.g. to save only once.

**Built for gamepad navigation.** Hover updates appearance without stealing focus. Composite controls (option selector, toggle buttons) are one focusable unit that takes Left/Right directly, and their inner buttons never take focus. Sliders and the input box forward focus to their inner control.

**No dependencies.** The plugin does not depend on Shared UI or Shared Input Bindings. Saving key bindings or settings stays in your project, or in those plugins.

---

## Buttons

### Shared Button — `USharedButton`

Interaction, selection and optional hold-to-confirm for a designer-built button.

| Part | Type | Required |
|---|---|---|
| `Button` | Button (or Shared Shape Button) | Yes. The interaction and navigation surface. |
| `ButtonText` | Shared Text Block | No. The label; image-only buttons can omit it. |

| Property | Default | Description |
|---|---|---|
| `Button Label` | — | Text shown on `ButtonText`. Hidden when the Blueprint has no `ButtonText`. |
| `Requires Hold` | `false` | Activates only after being held for `Hold Duration`, e.g. destructive or confirming actions. A left mouse press or any Accept key (Enter, Space, gamepad A / Cross) starts the hold. |
| `Hold Duration` | 1 s | Real time, so it also runs while the game is paused. |
| `Cancel Hold On Pointer Leave` | `true` | Cancels a mouse hold when the pointer leaves the button. |
| `Select With Horizontal Navigation` | `false` | Left deselects and Right selects while focused, e.g. for a toggle switch. Up and Down still move focus. |

| Event | Fires when |
|---|---|
| `On Clicked` | The button activated (after the hold, if any). |
| `On Focused` / `On Unfocused` | The button gained focus / lost it for every user. |
| `On Highlight Changed` | Hovered or focused changed. |
| `On Selection Changed` | `SetSelected` or horizontal navigation changed the selected state. |
| `On Pressed Changed` / `On Enabled Changed` | Pressed or the button's own enabled flag changed. |
| `On Hold Progress` / `On Hold Completed` / `On Hold Cancelled` | Hold progress (0–1), completion (then `On Clicked`), or an early end. |

Blueprint hook: **On Appearance State Changed** `(Highlighted, Pressed, Selected, Enabled)`.

### Shared Shape Button — `USharedShapeButton`

A `Button` whose mouse interaction is limited to the opaque part of a **hit mask** texture, stretched across the button. Use it as the `Button` inside a Shared Button for round or irregular shapes. Keyboard and gamepad input are unaffected.

| Property | Default | Description |
|---|---|---|
| `Hit Mask Texture` | None | Shape of the interactive area, independent of the visuals. Use a small dedicated mask (64×64 or 128×128). None restores rectangular interaction. |
| `Hit Mask Threshold` | 0.5 | The mask is interactive where its value is above this. |

> Transparent areas stop the button from reacting, but do not pass the click to widgets underneath. Overlapping shape buttons are not supported.

---

## Controls

Each control below is subclassed in a Widget Blueprint with the listed parts, except the Analog Slider and Combo Box, which are used directly from the palette.

### Shared Slider — `USharedSlider`

A slider with an optional value text box, kept in sync both ways.

| Part | Type | Required |
|---|---|---|
| `Slider` | Slider or Shared Analog Slider | Yes |
| `ValueTextBox` | Editable Text Box (e.g. Shared Editable Text Box) | No |

- **Properties:** `Value`, `Min Value`, `Max Value`, `Step Size`, `Minimum/Maximum Fractional Digits`, `Text Box Editable`.
- **Functions:** `SetValue`, `SetRange`, `SetStepSize`, `SetFractionalDigits` (all silent), `GetDynamicBarMaterial` (a dynamic instance of the bar's material, e.g. to animate a fill).
- **Events:** `On Value Changed` (while dragging), `On Value Committed` (drag released, a key or gamepad step, or typed text), `On Highlight Changed`.
- **Blueprint hook:** **On Appearance State Changed** `(Highlighted, Dragging, Enabled)`.

### Shared Analog Slider — `USharedAnalogSlider`

A native Slider with a fill from the minimum to the thumb, and smooth left-stick adjustment: the further the stick, the faster the value moves.

| Property | Default | Description |
|---|---|---|
| `Fill Brush`, `Fill Color` / `Hovered Fill Color` / `Disabled Fill Color` | — / White | The fill, painted over the track at its thickness. |
| `Enable Analog Adjustment` | `true` | The focused slider follows the left stick along its orientation. |
| `Analog Dead Zone` | 0.25 | Stick magnitude ignored before the value moves. |
| `Analog Full Range Time` | 2 s | Time to cross the whole range at full tilt. |
| `Navigation Step Multiplier` | 1 | Multiplies `Step Size` for keyboard and D-pad steps, without changing mouse or text precision. |

### Shared Option Selector — `USharedOptionSelector`

Cycles through text options with Left/Right or its arrow buttons.

| Part | Type | Required |
|---|---|---|
| `TextValue` | Shared Text Block | Yes. Shows the selected option. |
| `SelectPreviousBtn`, `SelectNextBtn` | Button (or Shared Shape Button) | Yes. Made non-focusable, and disabled when they cannot step. |

- **Properties:** `Options`, `Default Selected Index`, `Wrap Selection`.
- **Functions:** `SetOptions`, `AddOption`, `RemoveOption`, `ClearOptions`, `SetSelectedIndex`, `SetSelectedOption` (all silent); `SelectPreviousOption` / `SelectNextOption` (act as player input and broadcast); `CanSelectPrevious` / `CanSelectNext`.
- **Events:** `On Selection Changed` (player changes only), `On Interaction State Changed`.
- **Blueprint hooks:** **On Appearance State Changed** `(Highlighted, Enabled)`, and **On Options Updated** `(SelectedIndex, OptionCount)`, which fires on every change including silent ones, e.g. to refresh page dots.

> The selector itself is the focusable unit. If it is placed inside another widget with a `Self Hit Test Invisible` root, set that instance to `Visible`: gamepad navigation cannot reach widgets that are not hit-testable.

### Shared Toggle Buttons — `USharedToggleButtons`

A two-choice segmented control (e.g. Off / On) built from two Shared Buttons. Left selects the first, Right the second.

| Part | Type | Required |
|---|---|---|
| `FirstButton`, `SecondButton` | Shared Button | Yes |

- **Properties:** `First Button Text`, `Second Button Text`, `Default Selected Index` (0 or 1).
- **Functions:** `SetSelectedIndex` (silent), `SelectPrevious` / `SelectNext` (broadcast).
- **Events:** `On Selection Changed`, `On Highlight Changed`.

### Shared Tab List — `USharedTabList`

Generates one mutually exclusive tab button per label.

| Part | Type | Required |
|---|---|---|
| `TabsContainer` | Any panel (Horizontal Box, Vertical Box, Wrap Box…) | Yes. Its children are rebuilt by the tab list. |

- **Properties:** `Tab Button Class` (a Shared Button Blueprint), `Tab Labels`, `Default Selected Index`, `Tab Spacing`, `Orientation`, `Wrap Selection`.
- **Functions:** `SelectTab`, `SelectPreviousTab` / `SelectNextTab` (e.g. from shoulder buttons), `SetTabLabels`, `GetTabAtIndex`.
- **Override:** `Request Tab Selection`, to defer a tab change, e.g. while asking to apply pending changes.
- **Event:** `On Tab Selection Changed` `(Index, Label)`.

Generated tabs are not focusable, so directional navigation stays in the page content. Bind tab switching to your own input.

### Shared Combo Box — `USharedComboBox`

A native Combo Box (String) that also reports hover, focus and the list closing, which the engine widget does not expose. It fixes two gamepad issues of the native widget: Back closes only the open list instead of reaching the menu, and Accept opens and commits in one press each.

- **Events:** `On Interaction State Changed` `(Hovered, Focused)`, `On Menu Closed`, plus every native Combo Box event.
- A gamepad commit fires the native `On Selection Changed` with the **Direct** select type. Do not filter Direct selections out.

### Shared Color Picker — `USharedColorPicker`

Edits a color with hue, saturation, brightness and opacity sliders, a preview and an optional hex code. Hue survives greys and black.

| Part | Type | Required |
|---|---|---|
| `HueSlider`, `SaturationSlider`, `BrightnessSlider` | Shared Slider | Yes |
| `ColorPreview` | Image | Yes. Put a checkerboard behind it to show opacity. |
| `OpacitySlider` | Shared Slider | No. Collapsed when `Edit Opacity` is off. |
| `HexTextBox` | Editable Text Box | No. Shows and accepts `#RRGGBB` / `#RRGGBBAA`. |

- **Functions:** `SetColor` (silent, and remembered), `GetColor`, `RevertColor`, `GetHexCode`, `SetEditOpacity`.
- **Event:** `On Color Changed`, continuously while dragging.
- **Blueprint hook:** **On Color State Changed** `(Color, Hue, Saturation, Brightness, Opacity)`.
- When a slider's bar brush is a material, the picker sets its `Hue`, `Saturation` and `Brightness` scalar parameters (0–1) on every change, so the tracks can show live gradients.
- The picker has no OK button: the owner reads `GetColor` to accept and calls `RevertColor` to cancel.

### Shared Input Box — `USharedInputBox`

Captures the next key, mouse button, wheel step or gamepad button, for a rebinding menu. It holds no binding logic: validate in `Is Key Accepted` and store the key from `On Key Captured`.

| Part | Type | Required |
|---|---|---|
| `CaptureButton` | Button | Yes. Clicking it starts listening. |
| `KeyText` | Shared Text Block | Yes. Messages, and the key's name when no icon is shown. |
| `KeyIcon` | Shared Key Icon | No. Shows the key as an icon. |

| Property | Default | Description |
|---|---|---|
| `Clear Keys` | Delete, Backspace, Right Mouse Button, Gamepad Face Button Left | Empty the key **before** listening starts: keys and gamepad buttons while the box is focused, mouse buttons while it is hovered. While listening they are captured like any other input. |
| `Cancel Keys` | Escape, Gamepad Face Button Right | Stop listening without changing the key. |
| `Accept Keyboard Mouse` / `Accept Gamepad` | `true` / `true` | Device families the box accepts. |
| `Stop Listening On Capture` | `true` | Off keeps listening after a capture until cancelled. |
| `Show Keyboard Icons` | `true` | Off shows keyboard keys as text; mouse and gamepad keys keep their icon. |
| `Listening Text` / `Empty Text` | "Press a key" / "None" | Messages (class defaults). |

- **Functions:** `StartListening`, `CancelListening`, `SetKey` (silent), `ClearKey`.
- **Overrides:** `Is Key Accepted(Key)`, `Is Clear Allowed` (e.g. refuse for actions that must stay bound).
- **Events:** `On Key Captured`, `On Key Rejected`, `On Key Cleared`, `On Listening Cancelled`, `On Listening Changed`, `On Highlight Changed`, `On Interaction State Changed`.
- **Blueprint hook:** **On Appearance State Changed** `(Highlighted, Listening, Enabled)`.

While listening, every input of the owning player is consumed before widgets or the game see it, and so are the releases of keys pressed meanwhile. A captured Escape or gamepad B cannot also close your menu.

---

## Text

### Shared Text Style — data asset

Reusable typography: `Font` (family, typeface, size, outline, letter spacing), plus an optional `Font Color` and drop shadow. Create one per text role (title, body, label…) and change your menu's typography in one place.

### Shared Text Block — `USharedTextBlock`

A Text Block with a `Text Style`. The style owns font and shadow, and color when it opts in. With `Auto Collapse With Empty Text`, the widget collapses while its text is empty, e.g. an optional button label.

### Shared Editable Text Box — `USharedEditableTextBox`

An Editable Text Box that takes its **font** from a `Text Style`. Color, backgrounds and padding stay on the widget.

---

## Icons and Key Icons

### Shared Icon — `USharedIcon`

A self-building icon from the palette: a background brush, a glyph brush and optional text, stacked and scaled uniformly to `Width × Height`. Glyph offset and rotation, text style, offset and line height are all adjustable.

### Shared Key Icon Set — data asset

Maps physical keys to their look, for one device family (keyboard and mouse, or one gamepad family).

| Field | Description |
|---|---|
| `Key Icons` | Per-key definition: **Background** (None, the set's keycap, or a custom brush; keycap width ratio for wide keys such as Space), **Content** (Text or Glyph texture) with per-key font, size, color, offset and rotation overrides, and **Fallback Text** for text-only displays. |
| `Keycap Background Brush` | Background of keycap keys. A Rounded Box brush gives fill, outline and corner radius. |
| `Default Text Font`, `Default Text Line Height`, `Default Text Color` | Defaults for text keys and fallback labels. |
| `Reference Icon Height` | Icon height at which authored font sizes apply; fonts scale with the icon. |
| `Default Glyph Color` | Glyph tint. White keeps the artwork's colors. |

Keys with no definition are drawn as a keycap with the key's name, so an incomplete set still shows every key. `ResolveKeyIcon(Key, Height)` and `GetFallbackText(Key)` are available for custom widgets.

### Shared Key Icon — `USharedKeyIcon`

Draws one key from the set in Project Settings that matches the key's device. Set `Key` and `Icon Height`; the width follows the key (wider keycaps for Space). `Key Icon Set Override` forces a set, e.g. a PlayStation-only screen.

**Gamepad family.** Gamepad icons use the set for the current gamepad type. Call `SetPreferredGamepadType(Xbox / PlayStation / Switch)` from your settings or device detection, and every key icon refreshes. The choice is not saved, and it applies to the whole game, not per player.

---

## Project Settings Reference

`Project Settings → Plugins → Shared Menu Widgets` (class `USharedMenuWidgetsSettings`, saved to `DefaultGame.ini`).

| Setting | Default | Description |
|---|---|---|
| `Keyboard Mouse Key Icon Set` | None | Icon set for keyboard and mouse keys. Loaded only when needed. |
| `Gamepad Key Icon Sets` | empty | One icon set per gamepad family (Xbox, PlayStation, Switch). |
| `Default Gamepad Type` | Xbox | Gamepad family used until the game calls `SetPreferredGamepadType`. |

---

## Content

Enable **Show Plugin Content** in the content browser to see `Plugins/SharedMenuWidgets/Content/`. Everything is a working example and a starting point: duplicate it into your project to restyle it.

### Widget templates

| Asset | Parent | What it is |
|---|---|---|
| `Widgets/ColorPicker/WBP_ColorPicker` | Shared Color Picker | A complete color picker: a preview over a checkerboard, and hue, saturation, brightness and opacity tracks. It has no hex field; add a `HexTextBox` to show one. |
| `Widgets/ColorPicker/WBP_ColorTrackSlider` | Shared Slider | One color track: a Shared Analog Slider, a value box and a focus outline. Its `Track Mode` variable picks the Hue, Saturation, Brightness or Opacity gradient. |
| `Widgets/ToggleSwitch/WBP_ToggleSwitch` | Shared Button | An On/Off switch drawn by one material. Click it or press Left/Right while focused (`Select With Horizontal Navigation` is on); its selected state is the value. Colors for on, off, hovered and disabled are variables. |

### Materials

All are UI-domain materials you can use as an Image brush.

| Asset | Use | Parameters |
|---|---|---|
| `Material/M_UI_OutlineGlow` | A rounded outline with an optional glow, sized to the widget, e.g. a focus or selection frame. | `OutlineColor`, `OutlineThickness`, `OutlineAlignment`, `OutlineSide` (per-side weight), `CornerRadius`, `GlowSize`, `GlowFalloff` |
| `Widgets/ColorPicker/M_UI_ColorTrack` | The color picker's track gradients. The picker drives `Hue`, `Saturation` and `Brightness` itself. | `Mode` (0 Hue, 1 Saturation, 2 Brightness, 3 Opacity), `CornerRadius`, checker size and colors |
| `Widgets/ColorPicker/MI_UI_ColorTrack_Hue` / `_Saturation` / `_Brightness` / `_Opacity` | One instance of the track material per `Mode`. | — |
| `Widgets/ColorPicker/M_UI_ColorThumb` | The tracks' slider thumb. | `Color`, `OutlineColor`, `OutlineThickness`, `CornerRadius` |
| `Widgets/ColorPicker/M_UI_Checkerboard` | A rounded checkerboard to show transparency behind a color preview. | `CheckerSize`, `CheckerColorA`, `CheckerColorB`, `CornerRadii` |
| `Widgets/ToggleSwitch/M_UI_ToggleSwitch` (+ `MI_UI_ToggleSwitch`) | The toggle switch: track and knob, animated by one value. | `SwitchState` (0 off – 1 on), `Color`, `ColorOn`, `StrokeColor`, `StrokeThickness`, `CornerRadius`, `Padding`, `KnobColor`, `KnobStrokeColor`, `KnobCornerRadius`, `KnobStrokeThickness`, `ShowTexture` (switch) |

### Material functions

Building blocks for your own UI materials. Drag them from the content browser into a material graph; `MF_UI_SDF_Box` and `MF_UI_BlendLayers` are also listed in the material palette.

| Asset | Use |
|---|---|
| `MaterialFunctions/MF_UI_SDF_Box` | A rounded rectangle measured in Slate units, matching a Rounded Box brush, so corners and strokes stay crisp at any widget size and DPI. Outputs `SDF` (signed distance), `Fill`, `Stroke` and `Glow` masks. Inputs: `CornerRadius` (per corner), `StrokeThickness`, `StrokeSides` (per-side weight), `StrokeAlignment` (inside / centered / outside), `GlowSize`, `GlowFalloff`, `InsetOverride`. |
| `MaterialFunctions/MF_UI_SDF_BoxAdvanced` | The same box, with `CornerChamfers`: 45° cut corners per corner, which the corner radius rounds off. Use it for angular, sci-fi frames. |
| `MaterialFunctions/MF_UI_BlendLayers` | Composites a top layer over a bottom layer ("over" blending). Inputs: `TopColor`, `TopAlpha`, `BottomColor`, `BottomAlpha`; outputs: `Color`, `Alpha`. Use it to stack a stroke over a fill, a glow under a shape, and so on. |

> **Exact widget size.** The SDF functions read the widget's real size from the brush. Set the Image brush's **Tiling** to *Both* and **Image Size** to *1 × 1*. Without it, they estimate the size from screen pixels and the `UIScale` input, which can drift with DPI.
>
> **Glow needs room.** A glow is drawn outside the box, which is inset by `GlowSize`. Give the widget the same amount of padding, or the glow is cut off.

---
## Troubleshooting

Warnings are logged to **`LogSharedMenuWidgets`**.

**The Widget Blueprint does not compile: "A required widget binding … was not found".**
A required part is missing or named differently. Names are case-sensitive and listed in each control's table.

**A control cannot be reached with the gamepad or keyboard.**
Gamepad navigation only reaches hit-testable widgets. The control, or the user widget that contains it, must be `Visible`, not `Self Hit Test Invisible` or `Not Hit-Testable`.

**My value is written back while I sync the control.**
Use the silent setters (`SetValue`, `SetSelectedIndex`, `SetColor`…) to sync, and listen to the change events for player edits only.

**Clear Keys do nothing while the box is listening.**
By design: while listening, every input is captured as the new key. Clear Keys work before listening, on a focused (keys and gamepad) or hovered (mouse) box.

**Key icons show plain key names.**
The icon set is not assigned in Project Settings for that device, or the key has no definition in the set. For gamepads, check that a set exists for the current gamepad type.

**A shape button reacts to clicks on its transparent corners.**
`Hit Mask Texture` is not set, or `Hit Mask Threshold` is too low for the mask.

# RamRocket Community Skins & Themes

Every skin in RamRocket is a lightweight `.ini` file inside the `themes/` folder next to `RamRocket.exe`.
Drop any `.ini` file in `themes/`, right-click the widget, and hit **Skins / Themes -> Reload Skins** to apply it live — no restart or rebuild needed.

## Included Starter Skins

| File | Name | Layout | Icon | Style |
|---|---|---|---|---|
| `obsidian-glass.ini` | Obsidian Glass | `capsule` | `spark` | Deep translucent obsidian glass + indigo glow (default) |
| `catppuccin-mocha.ini` | Catppuccin Mocha | `cards` | `spark` | Warm pastel Bento split tiles |
| `taskbar-minimal.ini` | Taskbar Minimal | `compact` | `sweep` | Ultra-slim 34px strip for TaskbarX / centered taskbars |
| `nord-frost.ini` | Nord Frost | `capsule` | `ring` | Nordic Polar Night translucent frost + cyan |
| `cyber-mono.ini` | Cyber Mono | `cards` | `bolt` | Sharp brutalist terminal HUD + emerald telemetry |

---

## Creating Your Own Skin

Copy any existing `.ini` file (for example `obsidian-glass.ini`), rename it to `your-skin-name.ini` (lowercase letters, digits, hyphens), and edit the keys below.

### `[Meta]`
- `name` — Display name shown in the skin switcher and menu.
- `author` — Your name or GitHub handle.
- `description` — Short one-line description.

### `[Layout]`
- `layout_style` — `capsule` | `compact` | `cards`
  - `capsule`: Rounded floating bar with micro progress bars under each metric.
  - `compact`: Ultra-slim single-line bar (`RAM 41% | CPU 12% | DSK 4%`) designed for taskbar setups.
  - `cards`: Bento-style translucent split tiles.
- `clean_icon` — `spark` | `bolt` | `sweep` | `ring`
- `clean_position` — `left` | `right`
- `show_progress_bars` — `1` or `0` (applies to `capsule` and `cards`)
- `show_dividers` — `1` or `0`
- `corner_radius` — `0` to `22` (logical px; `0`–`3` for sharp/cyberpunk, `10`–`14` for soft glass)
- `border_width` — `0.0` to `3.0`
- `font_family` — Any installed Windows font (e.g. `Segoe UI`, `Cascadia Mono`, `Consolas`, `JetBrains Mono`; falls back automatically to `Consolas`/`Segoe UI` if missing)
- `bold_values` — `1` or `0`

### `[Colors]`
Colors accept `#AARRGGBB` (alpha + RGB) or `#RRGGBB` (fully opaque).
- `bg_top`, `bg_bottom` — Main widget background gradient
- `tile_bg` — Inner card / button fill
- `border_color`, `divider_color` — Outer stroke & column dividers
- `accent`, `accent_hover` — Primary clean glyph, active toggles & hover ring
- `label_color`, `text_color`, `text_muted` — Typography hierarchy
- `ok_color`, `warn_color`, `crit_color` — Normal (<75%), Warning (75–87%), Critical (>=88%) levels
- `bar_track` — Micro progress bar track color
- `panel_bg_top`, `panel_bg_bottom`, `panel_border` — Toast popup & expanded drawer surface

---

## Submitting Your Skin to the Community

Want your skin featured in the official `themes/` pack?

1. **Fork** the repository and add `themes/<your-skin-name>.ini`.
2. **Test** it live in RamRocket across Collapsed, Toast, and Expanded drawer states (verify text contrast and legibility!).
3. **Open a Pull Request** (or use the **Community Skin Submission** Issue template if you prefer not to use Git) with a screenshot of your skin on your desktop.

# RamRocket Community Skins & Themes

Every skin in RamRocket is a lightweight `.ini` file inside the `themes/` folder next to `RamRocket.exe`.
Drop or save any `.ini` file in `themes/` — RamRocket watches the folder automatically (`ReadDirectoryChangesW`) and reloads your skin live with zero restart (or right-click **Skins / Themes -> Reload Skins** anytime).

## Included Curated Skins (19)

| File | Name | Layout | Icon | Style |
|---|---|---|---|---|
| `obsidian-glass.ini` | Obsidian Glass | `capsule` | `spark` | Deep translucent obsidian glass + indigo glow *(default)* |
| `mica-daylight.ini` | Mica Daylight | `cards` | `ring` | Crisp Windows 11 frosted porcelain light cards |
| `catppuccin-latte.ini` | Catppuccin Latte | `cards` | `spark` | Warm light paper Bento tiles + lavender accent |
| `paper-ink.ini` | Paper Ink | `compact` | `sweep` | E-ink warm ivory strip + charcoal ink + vermilion |
| `alabaster-sage.ini` | Alabaster Sage | `capsule` | `ring` | Soft alabaster glass + calm botanical sage |
| `tokyo-night.ini` | Tokyo Night | `capsule` | `spark` | Deep Tokyo midnight glass + periwinkle accent |
| `catppuccin-mocha.ini` | Catppuccin Mocha | `cards` | `spark` | Warm pastel Bento split tiles |
| `nord-frost.ini` | Nord Frost | `capsule` | `ring` | Nordic Polar Night translucent frost + cyan |
| `gruvbox-warm.ini` | Gruvbox Warm | `cards` | `sweep` | Matte espresso charcoal + parchment + vintage ochre |
| `kanagawa-wave.ini` | Kanagawa Wave | `cards` | `ring` | Hokusai sumi-ink tiles + parchment + carp gold |
| `everforest-dark.ini` | Everforest Dark | `capsule` | `sweep` | Low-glare forest slate + olive bars |
| `dracula-soft.ini` | Dracula Soft | `cards` | `bolt` | Tamed low-glare Dracula violet + mint |
| `rose-pine.ini` | Rosé Pine | `capsule` | `spark` | Muted midnight plum + dusty rose-gold |
| `espresso-brass.ini` | Espresso Brass | `capsule` | `sweep` | Roasted espresso glass + brushed brass |
| `amber-crt.ini` | Amber CRT | `cards` | `bolt` | Vintage P3 phosphor amber terminal HUD |
| `cyber-mono.ini` | Cyber Mono | `cards` | `bolt` | Sharp brutalist terminal HUD + emerald telemetry |
| `oled-pure.ini` | OLED Pure | `compact` | `ring` | True `#000000` black monochrome OLED strip |
| `graphite-strip.ini` | Graphite Strip | `compact` | `bolt` | Matte titanium strip + single industrial orange accent |
| `taskbar-minimal.ini` | Taskbar Minimal | `compact` | `sweep` | Ultra-slim 34px strip for TaskbarX / centered taskbars |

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

1. **Fork** the repository, add `themes/<your-skin-name>.ini`, and register its filename in `themes/manifest.json`.
2. **Test** it live in RamRocket across Collapsed, Toast, and Expanded drawer states (verify text contrast and legibility — keep `accent` bright enough for the dark checkbox checkmark).
3. **Open a Pull Request** (or use the **Submit Skin** dialog at [ramrocket.matthew-blog.workers.dev](https://ramrocket.matthew-blog.workers.dev) / the **Community Skin Submission** Issue template) with a screenshot of your skin on your desktop.

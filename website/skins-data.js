// Starter skins synced verbatim from themes/*.ini in phunguyen2009/RamRocket.
// Embedded so website/ deploys completely standalone (file://, Cloudflare Pages,
// Netlify, Vercel, or GitHub Pages) with zero extra HTTP fetches.
(function (root) {
  'use strict';

  const STARTER_SKINS = [
    {
      id: 'obsidian-glass',
      file: 'obsidian-glass.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/obsidian-glass.ini',
      ini: `[Meta]
name=Obsidian Glass
author=RamRocket
description=Deep translucent obsidian capsule with soft indigo glow and live micro-bars

[Layout]
layout_style=capsule
clean_icon=spark
clean_position=left
show_progress_bars=1
show_dividers=1
corner_radius=12
border_width=1.0
font_family=Segoe UI
bold_values=1

[Colors]
bg_top=#EC121622
bg_bottom=#EA0B0E17
tile_bg=#C41D2438
border_color=#A4566692
divider_color=#685C6E99
accent=#FF7B93FF
accent_hover=#FFA0B3FF
label_color=#FFB4C0D9
text_color=#FFF0F4FF
text_muted=#FF95A4C2
ok_color=#FF69D4B5
warn_color=#FFF5BE5C
crit_color=#FFF37082
bar_track=#783F4B6C
panel_bg_top=#F4131826
panel_bg_bottom=#F20B0E17
panel_border=#B05B6C9C`
    },
    {
      id: 'mica-daylight',
      file: 'mica-daylight.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/mica-daylight.ini',
      ini: `[Meta]
name=Mica Daylight
author=RamRocket
description=Crisp Windows 11 frosted porcelain cards tuned for bright desktops

[Layout]
layout_style=cards
clean_icon=ring
clean_position=left
show_progress_bars=1
show_dividers=0
corner_radius=10
border_width=1.0
font_family=Segoe UI
bold_values=1

[Colors]
bg_top=#F2F2F5FA
bg_bottom=#EFE7ECF4
tile_bg=#EAFFFFFF
border_color=#C4BAC4D4
divider_color=#88B8C2D2
accent=#FF3889D6
accent_hover=#FF2574C2
label_color=#FF566376
text_color=#FF171E29
text_muted=#FF637085
ok_color=#FF1E8E5A
warn_color=#FFC97A10
crit_color=#FFD13B52
bar_track=#78BAC5D6
panel_bg_top=#F7F5F7FB
panel_bg_bottom=#F5EBEEF5
panel_border=#CCB4C0D2`
    },
    {
      id: 'gruvbox-warm',
      file: 'gruvbox-warm.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/gruvbox-warm.ini',
      ini: `[Meta]
name=Gruvbox Warm
author=RamRocket
description=Matte espresso charcoal tiles with parchment text and vintage ochre accents

[Layout]
layout_style=cards
clean_icon=sweep
clean_position=left
show_progress_bars=1
show_dividers=0
corner_radius=5
border_width=1.0
font_family=Cascadia Mono
bold_values=1

[Colors]
bg_top=#F2282828
bg_bottom=#F01D2021
tile_bg=#DC32302F
border_color=#B8504945
divider_color=#80665C54
accent=#FFD79921
accent_hover=#FFFABD2F
label_color=#FFBDAE93
text_color=#FFEBDBB2
text_muted=#FFA89984
ok_color=#FFB8BB26
warn_color=#FFFABD2F
crit_color=#FFFB4934
bar_track=#80504945
panel_bg_top=#F6282828
panel_bg_bottom=#F41D2021
panel_border=#C4665C54`
    },
    {
      id: 'rose-pine',
      file: 'rose-pine.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/rose-pine.ini',
      ini: `[Meta]
name=Rosé Pine
author=RamRocket
description=Muted midnight plum glass with dusty rose-gold accent and foam telemetry

[Layout]
layout_style=capsule
clean_icon=spark
clean_position=right
show_progress_bars=1
show_dividers=1
corner_radius=13
border_width=1.0
font_family=Segoe UI
bold_values=1

[Colors]
bg_top=#EE191724
bg_bottom=#EC15131F
tile_bg=#CC26233A
border_color=#A8524F67
divider_color=#78403D52
accent=#FFEBBCBA
accent_hover=#FFF4D0CE
label_color=#FF908CAA
text_color=#FFE0DEF4
text_muted=#FF908CAA
ok_color=#FF9CCFD8
warn_color=#FFF6C177
crit_color=#FFEB6F92
bar_track=#80403D52
panel_bg_top=#F51F1D2E
panel_bg_bottom=#F3191724
panel_border=#B8524F67`
    },
    {
      id: 'graphite-strip',
      file: 'graphite-strip.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/graphite-strip.ini',
      ini: `[Meta]
name=Graphite Strip
author=RamRocket
description=Matte titanium monochrome taskbar strip with a single industrial orange accent

[Layout]
layout_style=compact
clean_icon=bolt
clean_position=left
show_progress_bars=0
show_dividers=1
corner_radius=4
border_width=1.0
font_family=Consolas
bold_values=1

[Colors]
bg_top=#EB1A1C20
bg_bottom=#E8141619
tile_bg=#D024272D
border_color=#A6434852
divider_color=#783A3F48
accent=#FFF07138
accent_hover=#FFFF8A54
label_color=#FF98A0AD
text_color=#FFF2F4F7
text_muted=#FF87909E
ok_color=#FF88C9A1
warn_color=#FFE5B567
crit_color=#FFE86A6A
bar_track=#7832363E
panel_bg_top=#F41A1C20
panel_bg_bottom=#F2131518
panel_border=#B84A505C`
    },
    {
      id: 'catppuccin-mocha',
      file: 'catppuccin-mocha.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/catppuccin-mocha.ini',
      ini: `[Meta]
name=Catppuccin Mocha
author=RamRocket
description=Warm pastel Bento tiles inspired by the Catppuccin Mocha palette

[Layout]
layout_style=cards
clean_icon=spark
clean_position=right
show_progress_bars=1
show_dividers=0
corner_radius=11
border_width=1.0
font_family=Segoe UI
bold_values=1

[Colors]
bg_top=#EE1E1E2E
bg_bottom=#EC181825
tile_bg=#D8313244
border_color=#A0585B70
divider_color=#7045475A
accent=#FFCBA6F7
accent_hover=#FFDDBFFF
label_color=#FFB4BCD6
text_color=#FFE0E6FA
text_muted=#FFA0A6C0
ok_color=#FFA6E3A1
warn_color=#FFF9E2AF
crit_color=#FFF38BA8
bar_track=#8045475A
panel_bg_top=#F51E1E2E
panel_bg_bottom=#F2181825
panel_border=#B0646880`
    },
    {
      id: 'taskbar-minimal',
      file: 'taskbar-minimal.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/taskbar-minimal.ini',
      ini: `[Meta]
name=Taskbar Minimal
author=RamRocket
description=Ultra-slim translucent status strip built to pair with TaskbarX and centered taskbars

[Layout]
layout_style=compact
clean_icon=sweep
clean_position=right
show_progress_bars=0
show_dividers=1
corner_radius=8
border_width=1.0
font_family=Cascadia Mono
bold_values=1

[Colors]
bg_top=#DC12141B
bg_bottom=#DC0D0F14
tile_bg=#B4222634
border_color=#88525B74
divider_color=#7058627A
accent=#FF64B5F6
accent_hover=#FF90CAF9
label_color=#FFAAB4C8
text_color=#FFF0F5FF
text_muted=#FF929DB4
ok_color=#FF5AD2A8
warn_color=#FFF2BA59
crit_color=#FFEF6B73
bar_track=#683A4154
panel_bg_top=#F212141C
panel_bg_bottom=#F00C0E14
panel_border=#A4525C76`
    },
    {
      id: 'nord-frost',
      file: 'nord-frost.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/nord-frost.ini',
      ini: `[Meta]
name=Nord Frost
author=RamRocket
description=Clean Scandinavian polar-night glass with crisp arctic cyan telemetry

[Layout]
layout_style=capsule
clean_icon=ring
clean_position=left
show_progress_bars=1
show_dividers=1
corner_radius=14
border_width=1.0
font_family=Segoe UI
bold_values=1

[Colors]
bg_top=#EB2B303C
bg_bottom=#E8232833
tile_bg=#C83B4252
border_color=#AA5C6982
divider_color=#784C566A
accent=#FF88C0D0
accent_hover=#FF98D4E4
label_color=#FFC8D2E2
text_color=#FFF2F5FA
text_muted=#FFAAB6CA
ok_color=#FFA3BE8C
warn_color=#FFEBCB8B
crit_color=#FFDF6C77
bar_track=#80434C5E
panel_bg_top=#F42B303C
panel_bg_bottom=#F2222732
panel_border=#B06484AE`
    },
    {
      id: 'cyber-mono',
      file: 'cyber-mono.ini',
      githubUrl: 'https://github.com/phunguyen2009/RamRocket/blob/main/themes/cyber-mono.ini',
      ini: `[Meta]
name=Cyber Mono
author=RamRocket
description=Razor-sharp brutalist terminal HUD with neon emerald telemetry

[Layout]
layout_style=cards
clean_icon=bolt
clean_position=left
show_progress_bars=1
show_dividers=0
corner_radius=3
border_width=1.2
font_family=Consolas
bold_values=1

[Colors]
bg_top=#F0090C10
bg_bottom=#EE06080B
tile_bg=#D8111820
border_color=#B800DC8E
divider_color=#7823443E
accent=#FF00F5A0
accent_hover=#FF5CFFC6
label_color=#FF7AC2AE
text_color=#FFEBFFF8
text_muted=#FF649F8E
ok_color=#FF00F5A0
warn_color=#FFFFD166
crit_color=#FFFF4D6D
bar_track=#78172C2A
panel_bg_top=#F6090D12
panel_bg_bottom=#F406080B
panel_border=#C800DC8E`
    }
  ];

  const exportObj = { STARTER_SKINS };
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = exportObj;
  } else {
    root.RamRocketSkinsData = exportObj;
  }
})(typeof globalThis !== 'undefined' ? globalThis : window);

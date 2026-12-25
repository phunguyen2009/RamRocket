// Pure JavaScript port of RamRocket's INI skin parser (src/theme.cpp),
// formatting helpers (src/metrics_math.hpp), and GitHub Release validator.
(function (root) {
  'use strict';

  const FALLBACK_RELEASE = {
    tag: 'v1.1.0',
    name: 'v1.1.0',
    releaseUrl: 'https://github.com/phunguyen2009/RamRocket/releases/tag/v1.1.0',
    downloadUrl: 'https://github.com/phunguyen2009/RamRocket/releases/latest/download/RamRocket-x64.zip',
    assetName: 'RamRocket-x64.zip',
    assetSizeBytes: 190579,
    publishedAt: null,
    isLive: false
  };

  function clamp(value, min, max) {
    if (!Number.isFinite(value)) return min;
    return Math.min(max, Math.max(min, value));
  }

  function clampScalePct(value) {
    const num = Number(value);
    if (!Number.isFinite(num)) return 100;
    return Math.round(clamp(num, 65, 200));
  }

  function parseBoolAscii(val, fallback) {
    const lo = String(val || '').trim().toLowerCase();
    if (lo === '1' || lo === 'true' || lo === 'yes' || lo === 'on') return true;
    if (lo === '0' || lo === 'false' || lo === 'no' || lo === 'off') return false;
    return fallback;
  }

  function parseHexColor(hex) {
    if (typeof hex !== 'string') return null;
    let s = hex.trim();
    if (s.startsWith('#')) s = s.slice(1);
    if (!/^[0-9a-fA-F]{6}([0-9a-fA-F]{2})?$/.test(s)) return null;

    if (s.length === 6) {
      return {
        a: 255,
        r: parseInt(s.slice(0, 2), 16),
        g: parseInt(s.slice(2, 4), 16),
        b: parseInt(s.slice(4, 6), 16)
      };
    }
    return {
      a: parseInt(s.slice(0, 2), 16),
      r: parseInt(s.slice(2, 4), 16),
      g: parseInt(s.slice(4, 6), 16),
      b: parseInt(s.slice(6, 8), 16)
    };
  }

  function colorToCss(c, alphaScale) {
    const scale = alphaScale === undefined ? 1.0 : clamp(alphaScale, 0.4, 1.0);
    const effA = clamp((c.a / 255) * scale, 0, 1);
    return `rgba(${c.r}, ${c.g}, ${c.b}, ${effA.toFixed(3)})`;
  }

  function colorWithAlpha(c, alphaByte, alphaScale) {
    const scale = alphaScale === undefined ? 1.0 : clamp(alphaScale, 0.4, 1.0);
    const effA = clamp((alphaByte / 255) * scale, 0, 1);
    return `rgba(${c.r}, ${c.g}, ${c.b}, ${effA.toFixed(3)})`;
  }

  function makeDefaultTheme() {
    return {
      id: 'obsidian-glass',
      name: 'Obsidian Glass',
      author: 'RamRocket',
      description: '',
      layout: 'capsule',
      cleanIcon: 'spark',
      cleanOnRight: false,
      showProgressBars: true,
      showDividers: true,
      cornerRadius: 12.0,
      borderWidth: 1.0,
      fontFamily: 'Segoe UI',
      boldValues: true,
      bgTop: { a: 228, r: 18, g: 21, b: 32 },
      bgBottom: { a: 224, r: 11, g: 14, b: 22 },
      tileBg: { a: 155, r: 28, g: 34, b: 52 },
      borderColor: { a: 140, r: 74, g: 86, b: 122 },
      dividerColor: { a: 78, r: 100, g: 114, b: 150 },
      accent: { a: 255, r: 124, g: 144, b: 255 },
      accentHover: { a: 255, r: 154, g: 172, b: 255 },
      labelColor: { a: 210, r: 148, g: 160, b: 188 },
      textColor: { a: 250, r: 232, g: 238, b: 252 },
      textMuted: { a: 200, r: 132, g: 146, b: 176 },
      okColor: { a: 255, r: 108, g: 212, b: 182 },
      warnColor: { a: 255, r: 246, g: 193, b: 92 },
      critColor: { a: 255, r: 243, g: 114, b: 128 },
      barTrack: { a: 95, r: 62, g: 72, b: 102 },
      panelBgTop: { a: 236, r: 18, g: 22, b: 34 },
      panelBgBottom: { a: 232, r: 11, g: 14, b: 23 },
      panelBorder: { a: 150, r: 78, g: 92, b: 130 }
    };
  }

  const COLOR_KEYS = {
    bg_top: 'bgTop',
    bg_bottom: 'bgBottom',
    tile_bg: 'tileBg',
    border_color: 'borderColor',
    divider_color: 'dividerColor',
    accent: 'accent',
    accent_hover: 'accentHover',
    label_color: 'labelColor',
    text_color: 'textColor',
    text_muted: 'textMuted',
    ok_color: 'okColor',
    warn_color: 'warnColor',
    crit_color: 'critColor',
    bar_track: 'barTrack',
    panel_bg_top: 'panelBgTop',
    panel_bg_bottom: 'panelBgBottom',
    panel_border: 'panelBorder'
  };

  function parseThemeText(id, content) {
    const t = makeDefaultTheme();
    if (id && typeof id === 'string') {
      t.id = id.trim().toLowerCase();
      t.name = id.trim();
    }
    if (typeof content !== 'string') return t;

    const lines = content.replace(/^\uFEFF/, '').split(/\r?\n/);
    for (let i = 0; i < lines.length; i++) {
      const line = lines[i].trim();
      if (!line || line.startsWith('#') || line.startsWith(';') || line.startsWith('[')) {
        continue;
      }
      const eq = line.indexOf('=');
      if (eq < 0) continue;

      const key = line.slice(0, eq).trim().toLowerCase();
      const val = line.slice(eq + 1).trim();

      if (key === 'name' && val) {
        t.name = val;
      } else if (key === 'author' && val) {
        t.author = val;
      } else if (key === 'description') {
        t.description = val;
      } else if (key === 'layout_style') {
        const lo = val.toLowerCase();
        if (lo === 'compact') t.layout = 'compact';
        else if (lo === 'cards' || lo === 'bento') t.layout = 'cards';
        else t.layout = 'capsule';
      } else if (key === 'clean_icon') {
        const lo = val.toLowerCase();
        if (lo === 'bolt' || lo === 'sweep' || lo === 'ring' || lo === 'spark') {
          t.cleanIcon = lo;
        } else {
          t.cleanIcon = 'spark';
        }
      } else if (key === 'clean_position') {
        t.cleanOnRight = val.toLowerCase() === 'right';
      } else if (key === 'show_progress_bars') {
        t.showProgressBars = parseBoolAscii(val, t.showProgressBars);
      } else if (key === 'show_dividers') {
        t.showDividers = parseBoolAscii(val, t.showDividers);
      } else if (key === 'corner_radius') {
        const n = Number(val);
        if (val !== '' && Number.isFinite(n)) {
          t.cornerRadius = clamp(n, 0, 22);
        }
      } else if (key === 'border_width') {
        const n = Number(val);
        if (val !== '' && Number.isFinite(n)) {
          t.borderWidth = clamp(n, 0, 3);
        }
      } else if (key === 'font_family' && val) {
        t.fontFamily = val;
      } else if (key === 'bold_values') {
        t.boldValues = parseBoolAscii(val, t.boldValues);
      } else if (Object.prototype.hasOwnProperty.call(COLOR_KEYS, key)) {
        const parsed = parseHexColor(val);
        if (parsed) {
          t[COLOR_KEYS[key]] = parsed;
        }
      }
    }

    return t;
  }

  function metricLevelColor(pct, theme, isRam) {
    const warn = isRam ? 75 : 70;
    const crit = isRam ? 88 : 90;
    if (pct >= crit) return theme.critColor;
    if (pct >= warn) return theme.warnColor;
    return theme.okColor;
  }

  function valueTextColor(pct, theme, isRam) {
    const warn = isRam ? 75 : 70;
    const crit = isRam ? 88 : 90;
    if (pct >= crit) return theme.critColor;
    if (pct >= warn) return theme.warnColor;
    return theme.textColor;
  }

  function formatBytesHuman(bytes) {
    const b = Math.max(0, Number(bytes) || 0);
    const KB = 1024;
    const MB = 1024 * 1024;
    const GB = 1024 * 1024 * 1024;
    if (b >= GB) return `${(b / GB).toFixed(2)} GB`;
    if (b >= MB) return `${Math.round(b / MB)} MB`;
    if (b >= KB) return `${Math.round(b / KB)} KB`;
    return `${Math.round(b)} B`;
  }

  function formatBytesCompact(bytes) {
    const b = Math.max(0, Number(bytes) || 0);
    const MB = 1024 * 1024;
    const GB = 1024 * 1024 * 1024;
    if (b >= GB) return `${(b / GB).toFixed(1)} GB`;
    return `${Math.round(b / MB)} MB`;
  }

  function resolveCssFont(fontFamily) {
    const req = String(fontFamily || '').trim();
    const lower = req.toLowerCase();
    const isMono = lower.includes('mono') || lower.includes('consolas') || lower.includes('code') || lower.includes('courier');
    const safeReq = req.replace(/["'\\;{}<>]/g, '');
    if (isMono) {
      return `'${safeReq}', 'Cascadia Mono', 'Consolas', ui-monospace, monospace`;
    }
    return `'${safeReq}', 'Segoe UI Variable', 'Segoe UI', system-ui, sans-serif`;
  }

  function isTrustedGitHubUrl(url) {
    if (typeof url !== 'string') return false;
    try {
      const u = new URL(url);
      if (u.protocol !== 'https:') return false;
      return u.hostname === 'github.com' || u.hostname === 'objects.githubusercontent.com';
    } catch (_) {
      return false;
    }
  }

  function parseGitHubRelease(payload, fallback) {
    const base = Object.assign({}, FALLBACK_RELEASE, fallback || {});
    if (!payload || typeof payload !== 'object') return base;

    const tag = typeof payload.tag_name === 'string' && payload.tag_name.trim()
      ? payload.tag_name.trim()
      : base.tag;
    const name = typeof payload.name === 'string' && payload.name.trim()
      ? payload.name.trim()
      : tag;
    const releaseUrl = isTrustedGitHubUrl(payload.html_url) ? payload.html_url : base.releaseUrl;
    const publishedAt = typeof payload.published_at === 'string' && !Number.isNaN(Date.parse(payload.published_at))
      ? payload.published_at
      : base.publishedAt;

    let downloadUrl = base.downloadUrl;
    let assetName = base.assetName;
    let assetSizeBytes = base.assetSizeBytes;

    if (Array.isArray(payload.assets) && payload.assets.length > 0) {
      const exactZip = payload.assets.find(
        (a) => a && typeof a.name === 'string' && a.name.toLowerCase() === 'ramrocket-x64.zip'
      );
      const anyZip = exactZip || payload.assets.find(
        (a) => a && typeof a.name === 'string' && a.name.toLowerCase().endsWith('.zip')
      );
      if (anyZip && isTrustedGitHubUrl(anyZip.browser_download_url)) {
        downloadUrl = anyZip.browser_download_url;
        assetName = anyZip.name;
        if (typeof anyZip.size === 'number' && Number.isFinite(anyZip.size) && anyZip.size > 0) {
          assetSizeBytes = anyZip.size;
        }
      }
    }

    return {
      tag,
      name,
      releaseUrl,
      downloadUrl,
      assetName,
      assetSizeBytes,
      publishedAt,
      isLive: true
    };
  }

  function slugifySkinFilename(name) {
    const raw = String(name || '')
      .trim()
      .normalize('NFKD')
      .replace(/[\u0300-\u036f]/g, '')
      .toLowerCase()
      .replace(/\.ini$/i, '')
      .replace(/[^a-z0-9]+/g, '-')
      .replace(/^-+|-+$/g, '')
      .slice(0, 40);
    return (raw || 'custom-skin') + '.ini';
  }

  function validateSkinIni(content) {
    const text = typeof content === 'string' ? content.replace(/^\uFEFF/, '').trim() : '';
    const errors = [];
    if (!text) {
      return { valid: false, errors: ['INI content is empty.'], theme: null, suggestedFile: 'custom-skin.ini' };
    }
    if (text.length > 16384) {
      errors.push('INI file exceeds 16 KB limit.');
    }

    let hasName = false;
    let validColorCount = 0;
    const lines = text.split(/\r?\n/);
    for (let i = 0; i < lines.length; i++) {
      const line = lines[i].trim();
      if (!line || line.startsWith('#') || line.startsWith(';') || line.startsWith('[')) continue;
      const eq = line.indexOf('=');
      if (eq < 0) continue;
      const key = line.slice(0, eq).trim().toLowerCase();
      const val = line.slice(eq + 1).trim();

      if (key === 'name' && val) hasName = true;
      if (Object.prototype.hasOwnProperty.call(COLOR_KEYS, key)) {
        if (parseHexColor(val)) {
          validColorCount++;
        } else {
          errors.push(`Line ${i + 1}: invalid hex color for ${key} (${val || 'empty'}). Use #AARRGGBB or #RRGGBB.`);
        }
      }
      if (key === 'layout_style') {
        const lo = val.toLowerCase();
        if (!['capsule', 'compact', 'cards', 'bento'].includes(lo)) {
          errors.push(`Line ${i + 1}: unknown layout_style "${val}" (use capsule, compact, or cards).`);
        }
      }
      if (key === 'clean_icon') {
        const lo = val.toLowerCase();
        if (!['spark', 'bolt', 'sweep', 'ring'].includes(lo)) {
          errors.push(`Line ${i + 1}: unknown clean_icon "${val}" (use spark, bolt, sweep, or ring).`);
        }
      }
    }

    if (!hasName) errors.push('Missing "name=" under [Meta].');
    if (validColorCount === 0) errors.push('Add at least one valid color key under [Colors] (e.g. bg_top, accent).');

    const theme = parseThemeText('preview', text);
    return {
      valid: errors.length === 0,
      errors,
      theme,
      suggestedFile: slugifySkinFilename(theme.name)
    };
  }

  function buildSubmissionUrls(opts) {
    const name = String((opts && opts.name) || 'Custom Skin').trim();
    const fileName = slugifySkinFilename((opts && opts.fileName) || name);
    const author = String((opts && opts.author) || '').trim();
    const ini = String((opts && opts.ini) || '').trim();

    const issueParams = new URLSearchParams({
      template: 'theme_submission.yml',
      title: `[Skin] ${name}`,
      skin_name: `${name} (${fileName})`,
      author: author || '@your-handle',
      ini_content: ini
    });
    const issueUrl = `https://github.com/phunguyen2009/RamRocket/issues/new?${issueParams.toString()}`;

    const prParams = new URLSearchParams({
      filename: fileName,
      value: ini + '\n'
    });
    const prUrl = `https://github.com/phunguyen2009/RamRocket/new/main/themes?${prParams.toString()}`;

    return {
      fileName,
      issueUrl,
      prUrl,
      tooLongForUrl: issueUrl.length > 7500
    };
  }

  const exportObj = {
    FALLBACK_RELEASE,
    clamp,
    clampScalePct,
    parseBoolAscii,
    parseHexColor,
    colorToCss,
    colorWithAlpha,
    makeDefaultTheme,
    parseThemeText,
    metricLevelColor,
    valueTextColor,
    formatBytesHuman,
    formatBytesCompact,
    resolveCssFont,
    isTrustedGitHubUrl,
    parseGitHubRelease,
    slugifySkinFilename,
    validateSkinIni,
    buildSubmissionUrls
  };

  if (typeof module !== 'undefined' && module.exports) {
    module.exports = exportObj;
  } else {
    root.RamRocketThemeParser = exportObj;
  }
})(typeof globalThis !== 'undefined' ? globalThis : window);

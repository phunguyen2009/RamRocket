// Faithful interactive RamRocket Win32 widget renderer matching src/renderer.cpp
// geometry, color rules, vector clean glyphs, expandable drawer, and honest trim toast.
(function (root) {
  'use strict';

  const P = root.RamRocketThemeParser;

  function escapeHtml(str) {
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  function renderCleanGlyphSvg(iconStyle, colorCss) {
    // Coordinates ported directly from DrawCleanGlyph() in src/renderer.cpp (34x34 unit space, centered at 17,17)
    switch (iconStyle) {
      case 'bolt':
        return `<svg viewBox="-17 -17 34 34" class="rr-glyph-svg" aria-hidden="true">
          <polygon fill="${colorCss}" points="1.4,-9.4 -6,1 -0.4,1 -2,9.4 6.2,-1.2 0.5,-1.2"/>
        </svg>`;
      case 'sweep':
        return `<svg viewBox="-17 -17 34 34" class="rr-glyph-svg" aria-hidden="true">
          <path fill="none" stroke="${colorCss}" stroke-width="1.9" stroke-linecap="round"
                d="M -6.4 -3.7 A 7.4 7.4 0 0 1 6.7 -3.1"/>
          <path fill="none" stroke="${colorCss}" stroke-width="1.9" stroke-linecap="round"
                d="M 6.4 3.7 A 7.4 7.4 0 0 1 -6.7 3.1"/>
          <circle fill="${colorCss}" cx="6.29" cy="-3.11" r="1.8"/>
          <circle fill="${colorCss}" cx="-6.29" cy="3.11" r="1.8"/>
        </svg>`;
      case 'ring':
        return `<svg viewBox="-17 -17 34 34" class="rr-glyph-svg" aria-hidden="true">
          <circle fill="none" stroke="${colorCss}" stroke-opacity="0.37" stroke-width="2" cx="0" cy="0" r="7.6"/>
          <path fill="none" stroke="${colorCss}" stroke-width="1.9" stroke-linecap="round"
                d="M 0 -7.6 A 7.6 7.6 0 1 1 -6.58 3.8"/>
          <circle fill="${colorCss}" cx="0" cy="0" r="2.6"/>
        </svg>`;
      case 'spark':
      default:
        return `<svg viewBox="-17 -17 34 34" class="rr-glyph-svg" aria-hidden="true">
          <path fill="${colorCss}"
                d="M 0 -9.2 C 1.3 -2.6, 2.6 -1.3, 9.2 0 C 2.6 1.3, 1.3 2.6, 0 9.2 C -1.3 2.6, -2.6 1.3, -9.2 0 C -2.6 -1.3, -1.3 -2.6, 0 -9.2 Z"/>
          <circle fill="${colorCss}" fill-opacity="0.9" cx="5.4" cy="-6.2" r="1.6"/>
        </svg>`;
    }
  }

  function renderChevronSvg(pointUp, colorCss) {
    const pts = pointUp ? '1,5.5 5,2 9,5.5' : '1,2 5,5.5 9,2';
    return `<svg viewBox="0 0 10 8" width="10" height="8" aria-hidden="true">
      <polyline fill="none" stroke="${colorCss}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" points="${pts}"/>
    </svg>`;
  }

  function createWidgetPreview(container, initialState, callbacks) {
    const state = Object.assign({
      theme: P.makeDefaultTheme(),
      mode: 'collapsed', // 'collapsed' | 'toast' | 'expanded'
      scalePct: 100,
      opacityPct: 100,
      isCleaning: false,
      isElevated: true,
      loadPreset: 'normal', // 'normal' | 'heavy'
      config: {
        trimWorkingSets: true,
        purgeStandbyList: true,
        flushModifiedList: false,
        alwaysOnTop: true,
        autoCleanEnabled: false,
        autoCleanThresholdPct: 85
      },
      snapshot: null,
      lastClean: {
        beforeRamPct: 46,
        afterRamPct: 41,
        freedInUseBytes: 584 * 1024 * 1024,
        freedCacheBytes: Math.round(1.3 * 1024 * 1024 * 1024),
        trimmedProcessCount: 42,
        isElevated: true,
        ntStandbyPurged: true,
        ntWorkingSetEmptied: true
      }
    }, initialState || {});

    function makeSnapshot(preset) {
      if (preset === 'heavy') {
        return {
          ramPercent: 78,
          cpuPercent: 92,
          diskPercent: 14,
          usedPhysBytes: Math.round(9.17 * 1024 * 1024 * 1024),
          totalPhysBytes: Math.round(11.75 * 1024 * 1024 * 1024),
          commitTotalBytes: Math.round(13.42 * 1024 * 1024 * 1024),
          commitLimitBytes: Math.round(17.50 * 1024 * 1024 * 1024),
          kernelNonpagedBytes: 312 * 1024 * 1024,
          kernelPagedBytes: 428 * 1024 * 1024,
          systemCacheBytes: Math.round(2.1 * 1024 * 1024 * 1024),
          topProcesses: [
            { name: 'chrome', count: 22, bytes: Math.round(2.4 * 1024 * 1024 * 1024) },
            { name: 'Code', count: 11, bytes: 860 * 1024 * 1024 },
            { name: 'UnrealEditor', count: 1, bytes: Math.round(1.8 * 1024 * 1024 * 1024) },
            { name: 'MsMpEng', count: 1, bytes: 310 * 1024 * 1024 }
          ]
        };
      }
      return {
        ramPercent: 46,
        cpuPercent: 12,
        diskPercent: 4,
        usedPhysBytes: Math.round(5.40 * 1024 * 1024 * 1024),
        totalPhysBytes: Math.round(11.75 * 1024 * 1024 * 1024),
        commitTotalBytes: Math.round(8.22 * 1024 * 1024 * 1024),
        commitLimitBytes: Math.round(17.50 * 1024 * 1024 * 1024),
        kernelNonpagedBytes: 248 * 1024 * 1024,
        kernelPagedBytes: 312 * 1024 * 1024,
        systemCacheBytes: Math.round(1.7 * 1024 * 1024 * 1024),
        topProcesses: [
          { name: 'chrome', count: 14, bytes: Math.round(1.2 * 1024 * 1024 * 1024) },
          { name: 'Code', count: 7, bytes: 420 * 1024 * 1024 },
          { name: 'MsMpEng', count: 1, bytes: 290 * 1024 * 1024 },
          { name: 'explorer', count: 1, bytes: 68 * 1024 * 1024 }
        ]
      };
    }

    if (!state.snapshot) {
      state.snapshot = makeSnapshot(state.loadPreset);
    }

    let cleanTimer = null;

    function notifyChange() {
      if (callbacks && typeof callbacks.onStateChange === 'function') {
        callbacks.onStateChange(state);
      }
    }

    function triggerClean() {
      if (state.isCleaning) return;
      state.isCleaning = true;
      render();

      cleanTimer = setTimeout(() => {
        const snap = state.snapshot;
        const beforePct = snap.ramPercent;
        const canTrim = state.config.trimWorkingSets;
        const canStandby = state.isElevated && state.config.purgeStandbyList;

        let freedInUse = 0;
        if (canTrim) {
          const factor = state.loadPreset === 'heavy' ? 0.14 : 0.11;
          freedInUse = Math.max(
            148 * 1024 * 1024,
            Math.round(snap.usedPhysBytes * factor)
          );
          if (snap.usedPhysBytes - freedInUse < 2.2 * 1024 * 1024 * 1024) {
            freedInUse = 96 * 1024 * 1024;
          }
          snap.usedPhysBytes = Math.max(2.1 * 1024 * 1024 * 1024, snap.usedPhysBytes - freedInUse);
          snap.ramPercent = Math.max(18, Math.round((snap.usedPhysBytes / snap.totalPhysBytes) * 100));
          snap.topProcesses = snap.topProcesses.map((proc, idx) => ({
            name: proc.name,
            count: proc.count,
            bytes: Math.max(36 * 1024 * 1024, Math.round(proc.bytes * (idx === 0 ? 0.72 : 0.84)))
          }));
        }

        let freedCache = 0;
        if (canStandby) {
          freedCache = Math.max(
            420 * 1024 * 1024,
            Math.round(snap.systemCacheBytes * 0.72)
          );
          snap.systemCacheBytes = Math.max(280 * 1024 * 1024, snap.systemCacheBytes - freedCache);
        }

        state.lastClean = {
          beforeRamPct: beforePct,
          afterRamPct: snap.ramPercent,
          freedInUseBytes: freedInUse,
          freedCacheBytes: freedCache,
          trimmedProcessCount: canTrim ? (state.loadPreset === 'heavy' ? 58 : 42) : 0,
          isElevated: state.isElevated,
          ntStandbyPurged: canStandby,
          ntWorkingSetEmptied: state.isElevated && canTrim
        };

        state.isCleaning = false;
        state.mode = 'toast';
        render();
        notifyChange();
      }, 460);
    }

    function renderPanelHtml(t, alphaScale) {
      if (state.mode === 'collapsed') return '';

      const panelRad = Math.min(t.cornerRadius, 14);
      const panelStyle = [
        `background: linear-gradient(180deg, ${P.colorToCss(t.panelBgTop, alphaScale)}, ${P.colorToCss(t.panelBgBottom, alphaScale)})`,
        `border: ${t.borderWidth > 0.05 ? `${Math.max(1, t.borderWidth)}px solid ${P.colorToCss(t.panelBorder, alphaScale)}` : 'none'}`,
        `border-radius: ${panelRad}px`
      ].join(';');

      if (state.mode === 'toast') {
        const lc = state.lastClean;
        let detailText;
        if (lc.isElevated && lc.ntStandbyPurged) {
          detailText = `RAM ${lc.beforeRamPct}% -> ${lc.afterRamPct}%  |  Standby -${P.formatBytesCompact(lc.freedCacheBytes)}`;
        } else if (!lc.isElevated) {
          detailText = `RAM ${lc.beforeRamPct}% -> ${lc.afterRamPct}%  |  ${lc.trimmedProcessCount} procs (user mode)`;
        } else if (lc.ntWorkingSetEmptied) {
          detailText = `RAM ${lc.beforeRamPct}% -> ${lc.afterRamPct}%  |  system-wide trim`;
        } else {
          detailText = `RAM ${lc.beforeRamPct}% -> ${lc.afterRamPct}%  |  ${lc.trimmedProcessCount} procs trimmed`;
        }

        return `
          <div class="rr-panel rr-toast" style="${panelStyle}" role="status" aria-live="polite">
            <span class="rr-toast-accent" style="background:${P.colorToCss(t.accent, alphaScale)}"></span>
            <button type="button" class="rr-toast-close" data-rr-action="close-toast" aria-label="Close notification"
                    style="color:${P.colorToCss(t.textMuted, alphaScale)}">×</button>
            <div class="rr-toast-title" style="color:${P.colorToCss(t.labelColor, alphaScale)}">Memory released</div>
            <div class="rr-toast-amount" style="color:${P.colorToCss(t.textColor, alphaScale)}">${escapeHtml(P.formatBytesHuman(lc.freedInUseBytes))}</div>
            <div class="rr-toast-sub" style="color:${P.colorToCss(t.textMuted, alphaScale)}">${escapeHtml(detailText)}</div>
          </div>
        `;
      }

      // Expanded drawer (358px logical height)
      const subRad = Math.min(t.cornerRadius * 0.5, 6);
      const snap = state.snapshot;
      const divCss = P.colorToCss(t.dividerColor, alphaScale);
      const labelCss = P.colorToCss(t.labelColor, alphaScale);
      const textCss = P.colorToCss(t.textColor, alphaScale);
      const accentCss = P.colorToCss(t.accent, alphaScale);
      const warnCss = P.colorToCss(t.warnColor, alphaScale);
      const okCss = P.colorToCss(t.okColor, alphaScale);
      const barBg = P.colorWithAlpha(t.tileBg, 195, alphaScale);
      const sizeBg = P.colorWithAlpha(t.tileBg, 155, alphaScale);

      const chipStyle = (active, danger) => {
        const rad = Math.min(t.cornerRadius * 0.55, 6);
        if (danger) {
          return `border-radius:${rad}px;background:${P.colorWithAlpha(t.critColor, 92, alphaScale)};border:1px solid ${P.colorWithAlpha(t.critColor, 200, alphaScale)};color:${textCss}`;
        }
        if (active) {
          return `border-radius:${rad}px;background:${P.colorWithAlpha(t.accent, 82, alphaScale)};border:1px solid ${P.colorWithAlpha(t.accentHover, 235, alphaScale)};color:${textCss}`;
        }
        return `border-radius:${rad}px;background:${P.colorWithAlpha(t.tileBg, 175, alphaScale)};border:1px solid ${P.colorWithAlpha(t.borderColor, 160, alphaScale)};color:${labelCss}`;
      };

      const renderCheckbox = (action, checked, label, badge) => {
        const boxStyle = checked
          ? `background:${accentCss};border-color:${accentCss}`
          : `background:transparent;border-color:${P.colorWithAlpha(t.textMuted, 210, alphaScale)}`;
        const checkMark = checked
          ? `<svg viewBox="0 0 12 12" width="10" height="10" aria-hidden="true"><polyline fill="none" stroke="#0c1018" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" points="2,6.2 4.8,9 10,3.2"/></svg>`
          : '';
        return `
          <button type="button" class="rr-check-row" data-rr-action="${action}" role="checkbox" aria-checked="${checked}">
            <span class="rr-check-box" style="${boxStyle}">${checkMark}</span>
            <span class="rr-check-label" style="color:${textCss}">${escapeHtml(label)}</span>
            ${badge ? `<span class="rr-check-badge" style="color:${warnCss}">${escapeHtml(badge)}</span>` : ''}
          </button>
        `;
      };

      const procsHtml = snap.topProcesses.slice(0, 4).map((proc) => {
        const disp = proc.count > 1 ? `${proc.name} (${proc.count})` : proc.name;
        return `
          <div class="rr-stat-row rr-proc-row">
            <span class="rr-proc-name" style="color:${textCss}">${escapeHtml(disp)}</span>
            <span class="rr-stat-val" style="color:${labelCss}">${escapeHtml(P.formatBytesCompact(proc.bytes))}</span>
          </div>
        `;
      }).join('');

      return `
        <div class="rr-panel rr-drawer" style="${panelStyle}">
          <div class="rr-theme-bar" style="background:${barBg};border-radius:${subRad}px">
            <button type="button" class="rr-bar-btn" data-rr-action="theme-prev" aria-label="Previous skin" style="color:${labelCss};border-radius:${subRad}px">‹</button>
            <span class="rr-theme-name" style="color:${textCss}">${escapeHtml(t.name)}</span>
            <button type="button" class="rr-bar-btn" data-rr-action="theme-next" aria-label="Next skin" style="color:${labelCss};border-radius:${subRad}px">›</button>
          </div>

          <div class="rr-size-bar" style="background:${sizeBg};border-radius:${subRad}px">
            <span class="rr-size-lbl" style="color:${labelCss}">SIZE</span>
            <div class="rr-size-controls">
              <button type="button" class="rr-step-btn" data-rr-action="size-dec" aria-label="Decrease size" style="color:${labelCss};border-radius:${subRad}px">−</button>
              <button type="button" class="rr-size-pct" data-rr-action="size-reset" title="Click to reset to 100%" style="color:${textCss};border-radius:${subRad}px">${state.scalePct}%</button>
              <button type="button" class="rr-step-btn" data-rr-action="size-inc" aria-label="Increase size" style="color:${labelCss};border-radius:${subRad}px">+</button>
            </div>
          </div>

          <div class="rr-section-head">
            <span style="color:${accentCss}">MEMORY</span>
            <span style="color:${state.isElevated ? okCss : warnCss}">${state.isElevated ? 'ADMIN' : 'USER MODE'}</span>
          </div>

          <div class="rr-stats">
            <div class="rr-stat-row">
              <span style="color:${labelCss}">Physical</span>
              <span class="rr-stat-val" style="color:${textCss}">${escapeHtml(P.formatBytesHuman(snap.usedPhysBytes))} / ${escapeHtml(P.formatBytesHuman(snap.totalPhysBytes))}</span>
            </div>
            <div class="rr-stat-row">
              <span style="color:${labelCss}">Commit</span>
              <span class="rr-stat-val" style="color:${textCss}">${escapeHtml(P.formatBytesHuman(snap.commitTotalBytes))} / ${escapeHtml(P.formatBytesHuman(snap.commitLimitBytes))}</span>
            </div>
            <div class="rr-stat-row">
              <span style="color:${labelCss}">Kernel NP / P</span>
              <span class="rr-stat-val" style="color:${textCss}">${escapeHtml(P.formatBytesCompact(snap.kernelNonpagedBytes))} / ${escapeHtml(P.formatBytesCompact(snap.kernelPagedBytes))}</span>
            </div>
            <div class="rr-stat-row">
              <span style="color:${labelCss}">System Cache</span>
              <span class="rr-stat-val" style="color:${textCss}">${escapeHtml(P.formatBytesCompact(snap.systemCacheBytes))}</span>
            </div>
          </div>

          <div class="rr-divider" style="background:${divCss}"></div>

          <div class="rr-section-head">
            <span style="color:${accentCss}">TOP PROCESSES</span>
          </div>
          <div class="rr-stats">${procsHtml}</div>

          <div class="rr-divider" style="background:${divCss}"></div>

          <div class="rr-checks">
            ${renderCheckbox('toggle-ws', state.config.trimWorkingSets, 'Trim Working Sets', null)}
            ${renderCheckbox('toggle-standby', state.config.purgeStandbyList, 'Purge Standby List', state.isElevated ? null : '(Admin)')}
            ${renderCheckbox('toggle-modified', state.config.flushModifiedList, 'Flush Modified Pages', state.isElevated ? null : '(Admin)')}
          </div>

          <div class="rr-chips">
            <button type="button" class="rr-chip" data-rr-action="toggle-top" style="${chipStyle(state.config.alwaysOnTop, false)}">Top</button>
            <button type="button" class="rr-chip" data-rr-action="toggle-auto" style="${chipStyle(state.config.autoCleanEnabled, false)}">Auto ${state.config.autoCleanThresholdPct}%</button>
            <button type="button" class="rr-chip" data-rr-action="toggle-admin" style="${chipStyle(state.isElevated, false)}">${state.isElevated ? 'Admin' : 'Elevate'}</button>
            <button type="button" class="rr-chip" data-rr-action="collapse-drawer" style="${chipStyle(false, true)}">Exit</button>
          </div>
        </div>
      `;
    }

    function renderPillHtml(t, alphaScale) {
      const snap = state.snapshot;
      const isCompact = t.layout === 'compact';
      const isCards = t.layout === 'cards';
      const pillH = isCompact ? 34 : (isCards ? 52 : 50);
      const innerRad = Math.max(2, Math.min(t.cornerRadius - 3, 9));
      const chevRad = Math.max(2, Math.min(t.cornerRadius - 3, 8));

      const pillStyle = [
        `height: ${pillH}px`,
        `border-radius: ${t.cornerRadius}px`,
        `background: linear-gradient(180deg, ${P.colorToCss(t.bgTop, alphaScale)}, ${P.colorToCss(t.bgBottom, alphaScale)})`,
        `border: ${t.borderWidth > 0.05 ? `${Math.max(1, t.borderWidth)}px solid ${P.colorToCss(t.borderColor, alphaScale)}` : 'none'}`
      ].join(';');

      const glyphColor = state.isCleaning ? P.colorToCss(t.accentHover, alphaScale) : P.colorToCss(t.accent, alphaScale);
      const cleanBg = state.isCleaning
        ? P.colorWithAlpha(t.accent, 72, alphaScale)
        : P.colorToCss(t.tileBg, alphaScale);
      const cleanBorder = state.isCleaning
        ? `1px solid ${P.colorWithAlpha(t.accentHover, 210, alphaScale)}`
        : '1px solid transparent';

      const cleanBtnHtml = `
        <button type="button"
                class="rr-clean-btn${state.isCleaning ? ' is-cleaning' : ''}${t.cleanIcon === 'spark' || t.cleanIcon === 'sweep' ? ' can-spin' : ''}"
                data-rr-action="clean"
                title="Trim memory now"
                aria-label="Trim memory now"
                style="width:${isCompact ? 28 : 38}px;border-radius:${innerRad}px;background:${cleanBg};border:${cleanBorder}">
          ${renderCleanGlyphSvg(t.cleanIcon, glyphColor)}
        </button>
      `;

      const metrics = [
        { label: 'RAM', val: snap.ramPercent, isRam: true },
        { label: 'CPU', val: snap.cpuPercent, isRam: false },
        { label: isCompact ? 'DSK' : 'DISK', val: snap.diskPercent, isRam: false }
      ];

      const metricsHtml = metrics.map((m, i) => {
        const valCol = P.colorToCss(P.valueTextColor(m.val, t, m.isRam), alphaScale);
        const barCol = P.colorToCss(P.metricLevelColor(m.val, t, m.isRam), alphaScale);
        const lblCol = P.colorToCss(t.labelColor, alphaScale);
        const trackCol = P.colorToCss(t.barTrack, alphaScale);
        const tileStyle = isCards
          ? `background:${P.colorToCss(t.tileBg, alphaScale)};border-radius:${chevRad}px`
          : '';
        const dividerHtml = (!isCards && t.showDividers && i < 2)
          ? `<span class="rr-col-div" style="background:${P.colorToCss(t.dividerColor, alphaScale)}"></span>`
          : '';
        const weight = t.boldValues ? 700 : 500;

        if (isCompact) {
          return `
            <div class="rr-metric rr-metric-compact" style="${tileStyle}">
              <span class="rr-m-label-compact" style="color:${lblCol}">${m.label}</span>
              <span class="rr-m-val-compact" style="color:${valCol};font-weight:${weight}">${m.val}%</span>
            </div>${dividerHtml}
          `;
        }

        const barHtml = t.showProgressBars
          ? `<div class="rr-bar-track" style="background:${trackCol}">
               <div class="rr-bar-fill" style="width:${Math.max(4, Math.min(100, m.val))}%;background:${barCol}"></div>
             </div>`
          : '';

        return `
          <div class="rr-metric${isCards ? ' rr-metric-card' : ''}" style="${tileStyle}">
            <span class="rr-m-label" style="color:${lblCol}">${m.label}</span>
            <span class="rr-m-val" style="color:${valCol};font-weight:${weight}">${m.val}%</span>
            ${barHtml}
          </div>${dividerHtml}
        `;
      }).join('');

      const chevBg = isCards ? P.colorWithAlpha(t.tileBg, 165, alphaScale) : 'transparent';
      const chevHtml = `
        <button type="button" class="rr-chev-btn" data-rr-action="toggle-drawer"
                title="Toggle diagnostics drawer" aria-label="Toggle diagnostics drawer"
                aria-expanded="${state.mode === 'expanded'}"
                style="width:${isCompact ? 22 : 24}px;border-radius:${chevRad}px;background:${chevBg}">
          ${renderChevronSvg(state.mode === 'expanded', P.colorToCss(t.labelColor, alphaScale))}
        </button>
      `;

      return `
        <div class="rr-pill rr-layout-${t.layout}" style="${pillStyle}">
          ${t.cleanOnRight ? '' : cleanBtnHtml}
          <div class="rr-metrics-group">${metricsHtml}</div>
          ${t.cleanOnRight ? cleanBtnHtml : ''}
          ${chevHtml}
        </div>
      `;
    }

    function render() {
      const t = state.theme;
      const alphaScale = P.clamp(state.opacityPct / 100, 0.4, 1.0);
      const scale = P.clampScalePct(state.scalePct) / 100;
      const fontStack = P.resolveCssFont(t.fontFamily);

      const logicalW = 284;
      const pillH = t.layout === 'compact' ? 34 : (t.layout === 'cards' ? 52 : 50);
      const panelH = state.mode === 'expanded' ? 358 : (state.mode === 'toast' ? 94 : 0);
      const logicalH = pillH + (panelH > 0 ? panelH + 6 : 0);

      const scaledW = Math.round(logicalW * scale);
      const scaledH = Math.round(logicalH * scale);

      container.innerHTML = `
        <div class="rr-scale-envelope" style="width:${scaledW}px;height:${scaledH}px">
          <div class="rr-widget-root" style="width:${logicalW}px;font-family:${escapeHtml(fontStack)};transform:scale(${scale});transform-origin:top left">
            ${renderPanelHtml(t, alphaScale)}
            ${renderPillHtml(t, alphaScale)}
          </div>
        </div>
      `;
    }

    container.addEventListener('click', (ev) => {
      const btn = ev.target.closest('[data-rr-action]');
      if (!btn) return;
      const action = btn.getAttribute('data-rr-action');

      switch (action) {
        case 'clean':
          triggerClean();
          break;
        case 'toggle-drawer':
          state.mode = state.mode === 'expanded' ? 'collapsed' : 'expanded';
          render();
          notifyChange();
          break;
        case 'close-toast':
        case 'collapse-drawer':
          state.mode = 'collapsed';
          render();
          notifyChange();
          break;
        case 'theme-prev':
          if (callbacks && callbacks.onCycleTheme) callbacks.onCycleTheme(-1);
          break;
        case 'theme-next':
          if (callbacks && callbacks.onCycleTheme) callbacks.onCycleTheme(1);
          break;
        case 'size-dec':
          state.scalePct = P.clampScalePct(state.scalePct - 5);
          render();
          notifyChange();
          break;
        case 'size-inc':
          state.scalePct = P.clampScalePct(state.scalePct + 5);
          render();
          notifyChange();
          break;
        case 'size-reset':
          state.scalePct = 100;
          render();
          notifyChange();
          break;
        case 'toggle-ws':
          state.config.trimWorkingSets = !state.config.trimWorkingSets;
          render();
          notifyChange();
          break;
        case 'toggle-standby':
          state.config.purgeStandbyList = !state.config.purgeStandbyList;
          render();
          notifyChange();
          break;
        case 'toggle-modified':
          state.config.flushModifiedList = !state.config.flushModifiedList;
          render();
          notifyChange();
          break;
        case 'toggle-top':
          state.config.alwaysOnTop = !state.config.alwaysOnTop;
          render();
          notifyChange();
          break;
        case 'toggle-auto':
          state.config.autoCleanEnabled = !state.config.autoCleanEnabled;
          render();
          notifyChange();
          break;
        case 'toggle-admin':
          state.isElevated = !state.isElevated;
          render();
          notifyChange();
          break;
        default:
          break;
      }
    });

    // Real Ctrl + Mouse Wheel resizing (5% steps), matching widget_window.cpp
    container.addEventListener('wheel', (ev) => {
      if (!ev.ctrlKey) return;
      ev.preventDefault();
      const delta = ev.deltaY < 0 ? 5 : -5;
      state.scalePct = P.clampScalePct(state.scalePct + delta);
      render();
      notifyChange();
    }, { passive: false });

    render();

    return {
      state,
      setTheme(theme) {
        state.theme = theme;
        render();
      },
      setMode(mode) {
        state.mode = mode;
        render();
        notifyChange();
      },
      setScalePct(pct) {
        state.scalePct = P.clampScalePct(pct);
        render();
        notifyChange();
      },
      setOpacityPct(pct) {
        state.opacityPct = Math.round(P.clamp(Number(pct) || 100, 50, 100));
        render();
        notifyChange();
      },
      setLoadPreset(preset) {
        state.loadPreset = preset === 'heavy' ? 'heavy' : 'normal';
        state.snapshot = makeSnapshot(state.loadPreset);
        render();
        notifyChange();
      },
      triggerClean,
      destroy() {
        if (cleanTimer) clearTimeout(cleanTimer);
      }
    };
  }

  const exportObj = { createWidgetPreview, renderCleanGlyphSvg };
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = exportObj;
  } else {
    root.RamRocketWidgetPreview = exportObj;
  }
})(typeof globalThis !== 'undefined' ? globalThis : window);

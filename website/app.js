// RamRocket Download & Interactive Preview Page Controller
(function () {
  'use strict';

  const P = window.RamRocketThemeParser;
  const SkinsData = window.RamRocketSkinsData;
  const WidgetPreview = window.RamRocketWidgetPreview;

  const REPO_API_LATEST = 'https://api.github.com/repos/phunguyen2009/RamRocket/releases/latest';

  const I18N = {
    en: {
      nav_download: 'Download',
      nav_preview: 'Skins',
      nav_install: 'Quick Start',
      nav_github: 'GitHub',
      hero_title: 'A 465 KB floating desktop monitor and honest RAM trimmer.',
      hero_lead:
        'Live RAM, CPU, and Disk telemetry in a portable Win32 executable with zero kernel drivers, zero background services, freely resizable HUD (65%–200%), and hot-reloadable .ini skins.',
      btn_download_prefix: 'Download',
      btn_github_repo: 'GitHub Repository',
      link_all_releases: 'All Releases',
      link_source_zip: 'Source Code (GPL-2.0)',
      link_build_ci: 'CI Builds',
      meta_platform: 'Windows 10/11 x64',
      meta_portable: 'Portable ZIP (no installer)',
      meta_drivers: '0 Kernel Drivers',
      meta_license: 'GPL-2.0 Open Source',
      stage_label: 'Interactive widget preview',
      stage_hint: 'Click the glyph to trim · Chevron to expand · Ctrl+Wheel to resize',
      ctrl_trim: 'Run Trim',
      ctrl_drawer: 'Drawer',
      ctrl_drawer_open: 'Close Drawer',
      ctrl_load_normal: 'Load: Normal',
      ctrl_load_heavy: 'Load: High',
      ctrl_scale: 'Scale',
      ctrl_bg_dark: 'Dark',
      ctrl_bg_light: 'Light',
      ctrl_bg_grid: 'Grid',
      ctrl_try_ini: 'Test .ini',
      ctrl_submit_skin: 'Submit Skin',
      drop_hint: 'Drop a RamRocket .ini skin file here to preview',
      submit_title: 'Submit a Community Skin',
      submit_desc:
        'Load or paste your RamRocket .ini skin to validate and preview it live, then submit to GitHub. Merged skins in themes/ appear on this page automatically.',
      submit_pick_file: 'Load .ini File',
      submit_use_current: 'Use Active Skin as Base',
      submit_author_label: 'Author credit',
      submit_filename_label: 'File name',
      submit_ini_label: 'Skin .ini content',
      submit_preview_btn: 'Preview on Stage',
      submit_issue_btn: 'Submit via GitHub Issue →',
      submit_pr_btn: 'Open Pull Request →',
      submit_status_ok: 'Valid .ini skin ready to submit:',
      submit_status_empty: 'Load a .ini file or paste your skin text to validate.',
      custom_skin_loaded: 'Loaded custom skin:',
      custom_skin_err: 'Could not read that .ini file.',
      sec_quickstart_title: 'Quick start',
      step1_title: 'Download the portable ZIP',
      step1_body:
        'Grab RamRocket-x64.zip from GitHub Releases. No installer, no background service, and standard user mode works right away.',
      step2_title: 'Extract exe + themes/ together',
      step2_body:
        'Keep RamRocket.exe next to the themes/ folder. Settings save atomically to config.ini beside the binary (with %APPDATA% fallback in read-only folders).',
      step3_title: 'Run, resize, and swap skins live',
      step3_body:
        'Click the glyph to trim RAM, hold Ctrl + Mouse Wheel to scale 65%–200%, or right-click to switch skins, adjust opacity, and lock position.',
      sec_honest_title: 'Honest memory numbers, zero kernel bloat',
      honest_p1:
        'Commercial "RAM boosters" often bundle kernel filter drivers and background services (~100+ MB commit) while claiming "1.8 GB freed" just from flushing Standby Cache that Windows already counted as Available.',
      honest_p2:
        'RamRocket trims accessible working sets in user mode (EmptyWorkingSet) and optionally runs elevated NT memory-list cleanup (NtSetSystemInformation). Physical In-Use reduction is always reported separately from Standby Cache eviction.',
      spec_heading: 'Measured Footprint (Windows 10 LTSC x64)',
      spec_k_zip: 'Portable Release Archive',
      spec_k_exe: 'Standalone .exe (MinGW static UCRT)',
      spec_k_ram: 'Active Private Working Set / Commit',
      spec_k_drivers: 'Kernel Drivers / Background Services',
      spec_k_deps: 'External Runtime DLLs',
      spec_v_deps: 'None (Windows system DLLs + UCRT)',
      spec_k_procs: 'Top Processes Query Scope',
      spec_v_procs: 'Limited handle, queried only while expanded',
      sec_skins_title: 'Starter skins and live .ini source',
      sec_skins_desc:
        'Every skin is a plain-text .ini file in themes/. Drop a file in, click Reload Skins, and it applies with zero restart. Select a skin above to inspect or download its exact .ini.',
      ini_copy: 'Copy .ini',
      ini_copied: 'Copied',
      ini_download: 'Save .ini',
      ini_view_gh: 'View on GitHub',
      skins_guide_link: 'Read 1-page Skin Authoring Guide',
      skins_submit_link: 'Submit a Community Skin (GitHub Issue)',
      preview_caption: 'Rendered native capture (docs/themes-preview.png) — click to zoom',
      sec_build_title: 'Build from source and GitHub links',
      build_desc: 'Requires Windows 10/11 (x64), CMake 3.20+, and either MinGW-w64 (UCRT GCC / Ninja) or Visual Studio 2022 (MSVC).',
      tab_mingw: 'MinGW-w64 + Ninja',
      tab_msvc: 'Visual Studio / MSVC',
      copy_cmd: 'Copy',
      gh_dir_title: 'GitHub & Documentation Links',
      gh_col_downloads: 'Downloads & Releases',
      gh_col_code: 'Source & Community',
      gh_col_docs: 'Localized READMEs',
      gh_link_repo: 'Main Repository (phunguyen2009/RamRocket)',
      gh_link_latest: 'Latest Release Page',
      gh_link_zip: 'Direct Download (RamRocket-x64.zip)',
      gh_link_releases: 'All Releases & Changelogs',
      gh_link_ci: 'GitHub Actions Windows x64 CI',
      gh_link_themes: 'themes/ Directory (9 Starter Skins)',
      gh_link_theme_guide: 'Skin Authoring Guide (themes/README.md)',
      gh_link_submit_skin: 'Community Skin Submission Form',
      gh_link_issues: 'Bug Reports & Feature Requests',
      gh_link_contrib: 'Contributing Guide (CONTRIBUTING.md)',
      gh_link_license: 'GNU GPL v2.0 License',
      support_title: 'Support the Author',
      support_desc: 'RamRocket is free and GPL-2.0 open source. If it earns a spot on your desktop:',
      support_bank_label: 'Techcombank (VietQR / Napas 247)',
      support_copy_acct: 'Copy Account',
      footer_note: 'GPL-2.0-only · Copyright © 2026 Nguyen Hoang Phu · Zero tracking, zero telemetry on this page.'
    },
    vi: {
      nav_download: 'Tải về',
      nav_preview: 'Giao diện',
      nav_install: 'Cách dùng',
      nav_github: 'GitHub',
      hero_title: 'Thanh theo dõi RAM/CPU/Disk 465 KB và dọn RAM trung thực.',
      hero_lead:
        'Một file .exe portable gọn nhẹ, 0 kernel driver, 0 dịch vụ nền, phóng to/thu nhỏ trực tiếp (65%–200%) và hỗ trợ skin .ini cộng đồng tải nóng không cần mở lại app.',
      btn_download_prefix: 'Tải',
      btn_github_repo: 'Mở GitHub Repo',
      link_all_releases: 'Tất cả bản phát hành',
      link_source_zip: 'Mã nguồn (GPL-2.0)',
      link_build_ci: 'Bản build CI',
      meta_platform: 'Windows 10/11 x64',
      meta_portable: 'ZIP Portable (không cần cài)',
      meta_drivers: '0 Kernel Driver',
      meta_license: 'Mã nguồn mở GPL-2.0',
      stage_label: 'Thử widget trực tiếp',
      stage_hint: 'Bấm biểu tượng để dọn RAM · Bấm mũi tên mở ngăn · Ctrl+Cuộn để chỉnh cỡ',
      ctrl_trim: 'Thử dọn RAM',
      ctrl_drawer: 'Mở ngăn',
      ctrl_drawer_open: 'Đóng ngăn',
      ctrl_load_normal: 'Tải: Bình thường',
      ctrl_load_heavy: 'Tải: Cao',
      ctrl_scale: 'Cỡ',
      ctrl_bg_dark: 'Nền tối',
      ctrl_bg_light: 'Nền sáng',
      ctrl_bg_grid: 'Lưới',
      ctrl_try_ini: 'Thử file .ini',
      ctrl_submit_skin: 'Gửi skin',
      drop_hint: 'Thả file skin .ini của RamRocket vào đây để xem trước',
      submit_title: 'Gửi skin cộng đồng lên RamRocket',
      submit_desc:
        'Chọn hoặc dán nội dung file .ini để kiểm tra lỗi màu và xem trước trực tiếp, sau đó gửi lên GitHub. Skin được duyệt vào themes/ sẽ tự hiện trên web.',
      submit_pick_file: 'Chọn file .ini',
      submit_use_current: 'Lấy skin đang xem làm mẫu',
      submit_author_label: 'Tên tác giả / @GitHub',
      submit_filename_label: 'Tên file (.ini)',
      submit_ini_label: 'Nội dung file .ini',
      submit_preview_btn: 'Xem thử trên widget',
      submit_issue_btn: 'Gửi qua GitHub Issue →',
      submit_pr_btn: 'Tạo Pull Request →',
      submit_status_ok: 'File .ini hợp lệ, sẵn sàng gửi:',
      submit_status_empty: 'Hãy chọn file .ini hoặc dán nội dung skin để kiểm tra.',
      custom_skin_loaded: 'Đã nạp skin tùy chỉnh:',
      custom_skin_err: 'Không đọc được file .ini đó.',
      sec_quickstart_title: 'Cách cài và dùng nhanh',
      step1_title: 'Tải file ZIP bản Portable',
      step1_body:
        'Tải RamRocket-x64.zip trực tiếp từ GitHub Releases. Không bộ cài đặt, không chạy dịch vụ nền, chạy ngay ở quyền user thường.',
      step2_title: 'Giải nén .exe cùng thư mục themes/',
      step2_body:
        'Giữ RamRocket.exe đặt cạnh thư mục themes/. Cấu hình tự lưu an toàn vào config.ini bên cạnh (tự chuyển về %APPDATA% nếu thư mục chỉ đọc).',
      step3_title: 'Chạy, chỉnh cỡ và đổi skin tức thì',
      step3_body:
        'Bấm biểu tượng để dọn RAM, giữ Ctrl + lăn chuột để chỉnh cỡ 65%–200%, hoặc chuột phải để đổi skin, độ mờ và khóa vị trí.',
      sec_honest_title: 'Số liệu RAM trung thực, không cài driver thừa',
      honest_p1:
        'Nhiều phần mềm "tăng tốc RAM" thương mại cài kèm nhiều kernel driver và tiến trình nền (~100+ MB) rồi báo ảo "giải phóng 1.8 GB" chỉ nhờ xóa Standby Cache vốn đã được Windows tính là Available.',
      honest_p2:
        'RamRocket cắt working set ở chế độ thường (EmptyWorkingSet) và tùy chọn nâng quyền Admin gọi NT memory-list (NtSetSystemInformation). Mức giảm RAM vật lý In-Use luôn báo tách bạch với Standby Cache.',
      spec_heading: 'Mức tiêu thụ đo thực tế (Windows 10 LTSC x64)',
      spec_k_zip: 'Gói tải Portable (.zip)',
      spec_k_exe: 'File .exe độc lập (MinGW static UCRT)',
      spec_k_ram: 'Active Private Working Set / Commit',
      spec_k_drivers: 'Kernel Driver / Dịch vụ nền',
      spec_k_deps: 'Thư viện DLL ngoài cần cài',
      spec_v_deps: 'Không có (chỉ DLL Windows + UCRT)',
      spec_k_procs: 'Truy vấn Top tiến trình',
      spec_v_procs: 'Quyền tối thiểu, chỉ đọc khi mở ngăn',
      sec_skins_title: '9 skin mẫu và mã nguồn .ini thực tế',
      sec_skins_desc:
        'Mỗi skin là một file văn bản .ini đặt trong themes/. Thả file vào và bấm Reload Skins là ăn ngay. Chọn skin phía trên để xem hoặc tải đúng file .ini gốc.',
      ini_copy: 'Chép .ini',
      ini_copied: 'Đã chép',
      ini_download: 'Lưu .ini',
      ini_view_gh: 'Xem trên GitHub',
      skins_guide_link: 'Đọc hướng dẫn tự làm skin (1 trang)',
      skins_submit_link: 'Gửi skin cộng đồng (GitHub Issue)',
      preview_caption: 'Ảnh chụp dựng thật từ app (docs/themes-preview.png) — bấm để phóng to',
      sec_build_title: 'Tự build từ mã nguồn và toàn bộ link GitHub',
      build_desc: 'Yêu cầu Windows 10/11 (x64), CMake 3.20+, cùng MinGW-w64 (UCRT GCC / Ninja) hoặc Visual Studio 2022 (MSVC).',
      tab_mingw: 'MinGW-w64 + Ninja',
      tab_msvc: 'Visual Studio / MSVC',
      copy_cmd: 'Chép lệnh',
      gh_dir_title: 'Danh mục liên kết GitHub & Tài liệu',
      gh_col_downloads: 'Tải về & Phát hành',
      gh_col_code: 'Mã nguồn & Cộng đồng',
      gh_col_docs: 'README đa ngôn ngữ',
      gh_link_repo: 'Kho mã nguồn chính (phunguyen2009/RamRocket)',
      gh_link_latest: 'Trang bản phát hành mới nhất',
      gh_link_zip: 'Link tải trực tiếp (RamRocket-x64.zip)',
      gh_link_releases: 'Tất cả bản phát hành & Changelog',
      gh_link_ci: 'GitHub Actions Windows x64 CI',
      gh_link_themes: 'Thư mục themes/ (9 skin gốc)',
      gh_link_theme_guide: 'Hướng dẫn tạo skin (themes/README.md)',
      gh_link_submit_skin: 'Mẫu gửi skin cộng đồng',
      gh_link_issues: 'Báo lỗi & Đề xuất tính năng',
      gh_link_contrib: 'Hướng dẫn đóng góp (CONTRIBUTING.md)',
      gh_link_license: 'Giấy phép GNU GPL v2.0',
      support_title: 'Ủng hộ tác giả',
      support_desc: 'RamRocket hoàn toàn miễn phí và mở nguồn theo GPL-2.0. Nếu tiện ích hữu ích với bạn:',
      support_bank_label: 'Techcombank (VietQR / Napas 247)',
      support_copy_acct: 'Chép số TK',
      footer_note: 'GPL-2.0-only · Bản quyền © 2026 Nguyen Hoang Phu · Trang tĩnh không tracking, không cookie theo dõi.'
    }
  };

  const BUILD_COMMANDS = {
    mingw: 'powershell -ExecutionPolicy Bypass -File .\\build.ps1',
    msvc: 'cmake -S . -B build -A x64\ncmake --build build --config Release\nctest --test-dir build -C Release --output-on-failure'
  };

  let currentLang = 'en';
  try {
    const saved = localStorage.getItem('ramrocket_lang');
    if (saved === 'en' || saved === 'vi') currentLang = saved;
  } catch (_) {}

  let currentRelease = Object.assign({}, P.FALLBACK_RELEASE);
  const skins = SkinsData.STARTER_SKINS.map((entry) => ({
    id: entry.id,
    file: entry.file,
    githubUrl: entry.githubUrl,
    ini: entry.ini,
    theme: P.parseThemeText(entry.id, entry.ini),
    isCustom: false
  }));
  let activeSkinIdx = 0;
  let activeBuildTab = 'mingw';

  const el = (id) => document.getElementById(id);

  function t(key) {
    return (I18N[currentLang] && I18N[currentLang][key]) || I18N.en[key] || key;
  }

  function applyTranslations() {
    document.documentElement.lang = currentLang;
    document.querySelectorAll('[data-i18n]').forEach((node) => {
      const key = node.getAttribute('data-i18n');
      if (key) node.textContent = t(key);
    });

    document.querySelectorAll('[data-lang-btn]').forEach((btn) => {
      const isCurrent = btn.getAttribute('data-lang-btn') === currentLang;
      btn.classList.toggle('is-active', isCurrent);
      btn.setAttribute('aria-pressed', String(isCurrent));
    });

    updateReleaseUi();
    updateDynamicControlLabels();
  }

  function updateReleaseUi() {
    const sizeLabel = P.formatBytesHuman(currentRelease.assetSizeBytes);
    const dlBtn = el('primary-download-btn');
    const dlText = el('primary-download-label');
    const dlMeta = el('primary-download-meta');
    const navVer = el('nav-version-badge');
    const specZip = el('spec-zip-size');
    const latestLink = el('gh-latest-release-link');
    const directZipLink = el('gh-direct-zip-link');

    if (dlBtn) dlBtn.href = currentRelease.downloadUrl;
    if (dlText) dlText.textContent = `${t('btn_download_prefix')} ${currentRelease.assetName}`;
    if (dlMeta) {
      const dateSuffix = currentRelease.publishedAt
        ? ` · ${new Date(currentRelease.publishedAt).toISOString().slice(0, 10)}`
        : '';
      dlMeta.textContent = `${currentRelease.tag} · ${sizeLabel}${dateSuffix}`;
    }
    if (navVer) navVer.textContent = currentRelease.tag;
    if (specZip) specZip.textContent = `${sizeLabel} (${currentRelease.tag})`;
    if (latestLink) latestLink.href = currentRelease.releaseUrl;
    if (directZipLink) directZipLink.href = currentRelease.downloadUrl;
  }

  let widget = null;

  function updateDynamicControlLabels() {
    if (!widget) return;
    const drawerBtn = el('ctrl-drawer-btn');
    if (drawerBtn) {
      const expanded = widget.state.mode === 'expanded';
      drawerBtn.textContent = expanded ? t('ctrl_drawer_open') : t('ctrl_drawer');
      drawerBtn.classList.toggle('is-active', expanded);
    }
    const loadBtn = el('ctrl-load-btn');
    if (loadBtn) {
      const isHeavy = widget.state.loadPreset === 'heavy';
      loadBtn.textContent = isHeavy ? t('ctrl_load_heavy') : t('ctrl_load_normal');
      loadBtn.classList.toggle('is-active', isHeavy);
    }
    const scaleSlider = el('ctrl-scale-slider');
    const scaleReadout = el('ctrl-scale-value');
    if (scaleSlider) scaleSlider.value = String(widget.state.scalePct);
    if (scaleReadout) scaleReadout.textContent = `${widget.state.scalePct}%`;
  }

  function renderSkinPills() {
    const host = el('skin-selector-list');
    if (!host) return;
    host.innerHTML = '';
    skins.forEach((s, idx) => {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'skin-pill' + (idx === activeSkinIdx ? ' is-active' : '');
      btn.setAttribute('aria-pressed', String(idx === activeSkinIdx));

      const swatch = document.createElement('span');
      swatch.className = 'skin-swatch';
      swatch.style.background = P.colorToCss(s.theme.accent, 1);

      const label = document.createElement('span');
      label.textContent = s.theme.name;

      btn.appendChild(swatch);
      btn.appendChild(label);
      btn.addEventListener('click', () => selectSkin(idx));
      host.appendChild(btn);
    });
  }

  function updateIniInspector() {
    const s = skins[activeSkinIdx];
    if (!s) return;

    const fileEl = el('ini-filename');
    const metaEl = el('ini-meta-tags');
    const codeEl = el('ini-source-code');
    const ghLink = el('ini-github-link');

    if (fileEl) fileEl.textContent = `themes/${s.file}`;
    if (metaEl) {
      metaEl.textContent = `${s.theme.layout} · ${s.theme.cleanIcon} · r=${s.theme.cornerRadius}px · ${s.theme.fontFamily}`;
    }
    if (codeEl) codeEl.textContent = s.ini;
    if (ghLink) {
      if (s.githubUrl) {
        ghLink.href = s.githubUrl;
        ghLink.hidden = false;
      } else {
        ghLink.hidden = true;
      }
    }
  }

  function selectSkin(index) {
    activeSkinIdx = ((index % skins.length) + skins.length) % skins.length;
    const s = skins[activeSkinIdx];
    if (widget) widget.setTheme(s.theme);
    renderSkinPills();
    updateIniInspector();
  }

  function loadCustomIniFile(file) {
    const notice = el('custom-skin-notice');
    if (!file) return;
    if (file.size > 131072) {
      if (notice) {
        notice.textContent = t('custom_skin_err');
        notice.hidden = false;
      }
      return;
    }

    const reader = new FileReader();
    reader.onload = () => {
      const text = String(reader.result || '');
      const baseId = file.name.replace(/\.ini$/i, '').trim() || 'custom-skin';
      const parsed = P.parseThemeText(baseId, text);
      const existingIdx = skins.findIndex((x) => x.isCustom && x.file.toLowerCase() === file.name.toLowerCase());
      const entry = {
        id: parsed.id,
        file: file.name,
        githubUrl: null,
        ini: text.trim(),
        theme: parsed,
        isCustom: true
      };
      if (existingIdx >= 0) {
        skins[existingIdx] = entry;
        selectSkin(existingIdx);
      } else {
        skins.push(entry);
        selectSkin(skins.length - 1);
      }
      if (notice) {
        notice.textContent = `${t('custom_skin_loaded')} ${parsed.name}`;
        notice.hidden = false;
      }
    };
    reader.onerror = () => {
      if (notice) {
        notice.textContent = t('custom_skin_err');
        notice.hidden = false;
      }
    };
    reader.readAsText(file);
  }

  async function copyTextWithFeedback(text, btn, idleKey) {
    if (!btn) return;
    const original = idleKey ? t(idleKey) : btn.textContent;
    try {
      if (navigator.clipboard && navigator.clipboard.writeText) {
        await navigator.clipboard.writeText(text);
      } else {
        const ta = document.createElement('textarea');
        ta.value = text;
        ta.setAttribute('readonly', '');
        ta.style.position = 'fixed';
        ta.style.opacity = '0';
        document.body.appendChild(ta);
        ta.select();
        document.execCommand('copy');
        document.body.removeChild(ta);
      }
      btn.textContent = t('ini_copied');
      setTimeout(() => {
        btn.textContent = idleKey ? t(idleKey) : original;
      }, 1500);
    } catch (_) {}
  }

  function updateBuildCommandUi() {
    const code = el('build-cmd-code');
    if (code) code.textContent = BUILD_COMMANDS[activeBuildTab] || BUILD_COMMANDS.mingw;
    document.querySelectorAll('[data-build-tab]').forEach((tab) => {
      const active = tab.getAttribute('data-build-tab') === activeBuildTab;
      tab.classList.toggle('is-active', active);
      tab.setAttribute('aria-selected', String(active));
    });
  }

  async function fetchLiveRelease() {
    if (window.location.protocol === 'file:') return;
    try {
      const res = await fetch(REPO_API_LATEST, {
        headers: { Accept: 'application/vnd.github+json' }
      });
      if (!res.ok) return;
      const data = await res.json();
      currentRelease = P.parseGitHubRelease(data, P.FALLBACK_RELEASE);
      updateReleaseUi();
    } catch (_) {
      // Offline or rate-limited: verified fallback stays in place.
    }
  }

  async function fetchLiveSkins() {
    if (window.location.protocol === 'file:') return;
    try {
      const res = await fetch('/api/skins', { headers: { Accept: 'application/json' } });
      if (!res.ok) return;
      const list = await res.json();
      if (!Array.isArray(list) || list.length === 0) return;

      const activeId = skins[activeSkinIdx] ? skins[activeSkinIdx].id : 'obsidian-glass';
      const customSkins = skins.filter((s) => s.isCustom);
      const next = [];
      for (let i = 0; i < list.length && i < 60; i++) {
        const item = list[i];
        if (!item || typeof item.id !== 'string' || typeof item.ini !== 'string' || !item.ini.trim()) continue;
        next.push({
          id: item.id,
          file: typeof item.file === 'string' ? item.file : `${item.id}.ini`,
          githubUrl: P.isTrustedGitHubUrl(item.githubUrl)
            ? item.githubUrl
            : `https://github.com/phunguyen2009/RamRocket/blob/main/themes/${item.id}.ini`,
          ini: item.ini.trim(),
          theme: P.parseThemeText(item.id, item.ini),
          isCustom: false
        });
      }
      if (next.length === 0) return;

      skins.length = 0;
      next.forEach((s) => skins.push(s));
      customSkins.forEach((s) => skins.push(s));
      const foundIdx = skins.findIndex((s) => s.id === activeId);
      activeSkinIdx = foundIdx >= 0 ? foundIdx : 0;
      if (widget) widget.setTheme(skins[activeSkinIdx].theme);
      renderSkinPills();
      updateIniInspector();
    } catch (_) {
      // Offline or static host without /api/skins: bundled STARTER_SKINS stays active.
    }
  }

  function setupSubmitDialog() {
    const dialog = el('submit-skin-dialog');
    if (!dialog || typeof dialog.showModal !== 'function') return;

    const openBtn = el('ctrl-submit-skin-btn');
    const openLink = el('open-submit-skin-link');
    const closeBtn = el('submit-dialog-close');
    const pickFileBtn = el('submit-pick-file-btn');
    const fileInput = el('submit-ini-file-input');
    const useCurBtn = el('submit-use-current-btn');
    const authorInput = el('submit-author-input');
    const fileNameInput = el('submit-filename-input');
    const ta = el('submit-ini-textarea');
    const statusBox = el('submit-validation-box');
    const previewBtn = el('submit-preview-btn');
    const issueBtn = el('submit-issue-btn');
    const prBtn = el('submit-pr-btn');

    let userEditedFilename = false;

    function syncValidation() {
      const raw = ta ? ta.value : '';
      if (!raw.trim()) {
        if (statusBox) {
          statusBox.className = 'submit-status';
          statusBox.textContent = t('submit_status_empty');
        }
        if (issueBtn) issueBtn.classList.add('is-disabled');
        if (prBtn) prBtn.classList.add('is-disabled');
        return null;
      }

      const res = P.validateSkinIni(raw);
      if (!res.valid) {
        if (statusBox) {
          statusBox.className = 'submit-status is-err';
          statusBox.textContent = res.errors.join('\n');
        }
        if (issueBtn) issueBtn.classList.add('is-disabled');
        if (prBtn) prBtn.classList.add('is-disabled');
        return res;
      }

      if (fileNameInput && !userEditedFilename) {
        fileNameInput.value = res.suggestedFile;
      }
      if (authorInput && !authorInput.value.trim() && res.theme.author && res.theme.author !== 'RamRocket') {
        authorInput.value = res.theme.author;
      }

      const urls = P.buildSubmissionUrls({
        name: res.theme.name,
        fileName: (fileNameInput && fileNameInput.value.trim()) || res.suggestedFile,
        author: (authorInput && authorInput.value.trim()) || res.theme.author,
        ini: raw
      });

      if (statusBox) {
        statusBox.className = 'submit-status is-ok';
        statusBox.textContent = `${t('submit_status_ok')} ${res.theme.name} (${urls.fileName} · ${res.theme.layout} · ${res.theme.cleanIcon})`;
      }
      if (issueBtn) {
        issueBtn.href = urls.issueUrl;
        issueBtn.classList.remove('is-disabled');
      }
      if (prBtn) {
        prBtn.href = urls.prUrl;
        prBtn.classList.remove('is-disabled');
      }
      return res;
    }

    function openDialog() {
      const active = skins[activeSkinIdx];
      if (ta && !ta.value.trim() && active && active.isCustom) {
        ta.value = active.ini;
        userEditedFilename = false;
      }
      syncValidation();
      dialog.showModal();
    }

    if (openBtn) openBtn.addEventListener('click', openDialog);
    if (openLink) {
      openLink.addEventListener('click', (ev) => {
        ev.preventDefault();
        openDialog();
      });
    }
    if (closeBtn) closeBtn.addEventListener('click', () => dialog.close());
    dialog.addEventListener('click', (ev) => {
      if (ev.target === dialog) dialog.close();
    });

    if (pickFileBtn && fileInput) {
      pickFileBtn.addEventListener('click', () => fileInput.click());
      fileInput.addEventListener('change', () => {
        const f = fileInput.files && fileInput.files[0];
        if (!f || f.size > 131072) return;
        const r = new FileReader();
        r.onload = () => {
          if (ta) ta.value = String(r.result || '').trim();
          if (fileNameInput) {
            fileNameInput.value = P.slugifySkinFilename(f.name);
            userEditedFilename = true;
          }
          syncValidation();
        };
        r.readAsText(f);
        fileInput.value = '';
      });
    }

    if (useCurBtn) {
      useCurBtn.addEventListener('click', () => {
        const s = skins[activeSkinIdx];
        if (!s || !ta) return;
        ta.value = s.ini;
        userEditedFilename = false;
        syncValidation();
      });
    }

    if (ta) ta.addEventListener('input', syncValidation);
    if (authorInput) authorInput.addEventListener('input', syncValidation);
    if (fileNameInput) {
      fileNameInput.addEventListener('input', () => {
        userEditedFilename = true;
        syncValidation();
      });
    }

    if (previewBtn) {
      previewBtn.addEventListener('click', () => {
        const res = syncValidation();
        if (!res || !res.valid || !ta) return;
        const fileName = P.slugifySkinFilename((fileNameInput && fileNameInput.value.trim()) || res.suggestedFile);
        const entry = {
          id: fileName.replace(/\.ini$/i, ''),
          file: fileName,
          githubUrl: null,
          ini: ta.value.trim(),
          theme: res.theme,
          isCustom: true
        };
        const existingIdx = skins.findIndex((x) => x.isCustom && x.file.toLowerCase() === fileName.toLowerCase());
        if (existingIdx >= 0) {
          skins[existingIdx] = entry;
          selectSkin(existingIdx);
        } else {
          skins.push(entry);
          selectSkin(skins.length - 1);
        }
        dialog.close();
      });
    }
  }

  function init() {
    const mount = el('widget-stage-mount');
    if (mount) {
      widget = WidgetPreview.createWidgetPreview(
        mount,
        {
          theme: skins[activeSkinIdx].theme,
          mode: 'toast',
          scalePct: 100
        },
        {
          onCycleTheme(delta) {
            selectSkin(activeSkinIdx + delta);
          },
          onStateChange() {
            updateDynamicControlLabels();
          }
        }
      );
    }

    // Language switch
    document.querySelectorAll('[data-lang-btn]').forEach((btn) => {
      btn.addEventListener('click', () => {
        const lang = btn.getAttribute('data-lang-btn');
        if (lang !== 'en' && lang !== 'vi') return;
        currentLang = lang;
        try {
          localStorage.setItem('ramrocket_lang', lang);
        } catch (_) {}
        applyTranslations();
      });
    });

    // Stage toolbar buttons
    const trimBtn = el('ctrl-trim-btn');
    if (trimBtn) trimBtn.addEventListener('click', () => widget && widget.triggerClean());

    const drawerBtn = el('ctrl-drawer-btn');
    if (drawerBtn) {
      drawerBtn.addEventListener('click', () => {
        if (!widget) return;
        widget.setMode(widget.state.mode === 'expanded' ? 'collapsed' : 'expanded');
      });
    }

    const loadBtn = el('ctrl-load-btn');
    if (loadBtn) {
      loadBtn.addEventListener('click', () => {
        if (!widget) return;
        widget.setLoadPreset(widget.state.loadPreset === 'heavy' ? 'normal' : 'heavy');
      });
    }

    const scaleSlider = el('ctrl-scale-slider');
    if (scaleSlider) {
      scaleSlider.addEventListener('input', () => {
        if (!widget) return;
        widget.setScalePct(Number(scaleSlider.value));
      });
    }

    const scaleReset = el('ctrl-scale-value');
    if (scaleReset) {
      scaleReset.addEventListener('click', () => widget && widget.setScalePct(100));
    }

    // Wallpaper backdrop switcher
    const stageSurface = el('desktop-stage-surface');
    document.querySelectorAll('[data-stage-bg]').forEach((btn) => {
      btn.addEventListener('click', () => {
        const bg = btn.getAttribute('data-stage-bg');
        if (stageSurface) {
          stageSurface.setAttribute('data-bg', bg);
        }
        document.querySelectorAll('[data-stage-bg]').forEach((b) => {
          const active = b === btn;
          b.classList.toggle('is-active', active);
          b.setAttribute('aria-pressed', String(active));
        });
      });
    });

    // Custom .ini file picker + drag & drop
    const iniInput = el('custom-ini-input');
    const tryIniBtn = el('ctrl-try-ini-btn');
    if (tryIniBtn && iniInput) {
      tryIniBtn.addEventListener('click', () => iniInput.click());
      iniInput.addEventListener('change', () => {
        if (iniInput.files && iniInput.files[0]) {
          loadCustomIniFile(iniInput.files[0]);
          iniInput.value = '';
        }
      });
    }

    if (stageSurface) {
      stageSurface.addEventListener('dragover', (ev) => {
        ev.preventDefault();
        stageSurface.classList.add('is-dragover');
      });
      stageSurface.addEventListener('dragleave', () => {
        stageSurface.classList.remove('is-dragover');
      });
      stageSurface.addEventListener('drop', (ev) => {
        ev.preventDefault();
        stageSurface.classList.remove('is-dragover');
        const file = ev.dataTransfer && ev.dataTransfer.files && ev.dataTransfer.files[0];
        if (file) loadCustomIniFile(file);
      });
    }

    // INI inspector actions
    const copyIniBtn = el('ini-copy-btn');
    if (copyIniBtn) {
      copyIniBtn.addEventListener('click', () => {
        const s = skins[activeSkinIdx];
        if (s) copyTextWithFeedback(s.ini, copyIniBtn, 'ini_copy');
      });
    }

    const dlIniBtn = el('ini-download-btn');
    if (dlIniBtn) {
      dlIniBtn.addEventListener('click', () => {
        const s = skins[activeSkinIdx];
        if (!s) return;
        const blob = new Blob([s.ini + '\n'], { type: 'text/plain;charset=utf-8' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = s.file;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        setTimeout(() => URL.revokeObjectURL(url), 1000);
      });
    }

    // Build tabs + copy
    document.querySelectorAll('[data-build-tab]').forEach((tab) => {
      tab.addEventListener('click', () => {
        activeBuildTab = tab.getAttribute('data-build-tab') || 'mingw';
        updateBuildCommandUi();
      });
    });

    const copyBuildBtn = el('build-copy-btn');
    if (copyBuildBtn) {
      copyBuildBtn.addEventListener('click', () => {
        copyTextWithFeedback(BUILD_COMMANDS[activeBuildTab] || BUILD_COMMANDS.mingw, copyBuildBtn, 'copy_cmd');
      });
    }

    // Bank account copy
    const copyAcctBtn = el('copy-bank-acct-btn');
    if (copyAcctBtn) {
      copyAcctBtn.addEventListener('click', () => {
        copyTextWithFeedback('19076665999014', copyAcctBtn, 'support_copy_acct');
      });
    }

    // Screenshot lightbox dialog
    const previewTrigger = el('preview-zoom-trigger');
    const previewDialog = el('preview-lightbox');
    const previewClose = el('preview-lightbox-close');
    if (previewTrigger && previewDialog && typeof previewDialog.showModal === 'function') {
      previewTrigger.addEventListener('click', () => previewDialog.showModal());
      if (previewClose) previewClose.addEventListener('click', () => previewDialog.close());
      previewDialog.addEventListener('click', (ev) => {
        if (ev.target === previewDialog) previewDialog.close();
      });
    }

    setupSubmitDialog();
    renderSkinPills();
    updateIniInspector();
    updateBuildCommandUi();
    applyTranslations();
    fetchLiveRelease();
    fetchLiveSkins();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();

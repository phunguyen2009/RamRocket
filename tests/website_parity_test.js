// SPDX-License-Identifier: GPL-2.0-only
// Node parity test verifying website/theme-parser.js and website/skins-data.js
// match themes/*.ini and themes/manifest.json on disk.
'use strict';

const assert = require('assert');
const fs = require('fs');
const path = require('path');

const rootDir = path.resolve(__dirname, '..');
const themesDir = path.join(rootDir, 'themes');
const websiteDir = path.join(rootDir, 'website');

if (!fs.existsSync(path.join(websiteDir, 'theme-parser.js'))) {
  console.log('Skipping website parity test (website/ not present).');
  process.exit(0);
}

const P = require(path.join(websiteDir, 'theme-parser.js'));
const { STARTER_SKINS } = require(path.join(websiteDir, 'skins-data.js'));

const diskFiles = fs.readdirSync(themesDir).filter((f) => f.endsWith('.ini')).sort();
const manifest = JSON.parse(fs.readFileSync(path.join(themesDir, 'manifest.json'), 'utf8')).slice().sort();

assert.deepStrictEqual(diskFiles, manifest, 'themes/manifest.json must match themes/*.ini');
assert.strictEqual(STARTER_SKINS.length, diskFiles.length, 'website/skins-data.js count must match themes/*.ini');

const jsByFile = new Map(STARTER_SKINS.map((s) => [s.file, s.ini.replace(/\r\n/g, '\n').trim()]));
for (const file of diskFiles) {
  const raw = fs.readFileSync(path.join(themesDir, file), 'utf8').replace(/\r\n/g, '\n').trim();
  assert.ok(jsByFile.has(file), `Missing ${file} in website/skins-data.js`);
  assert.strictEqual(jsByFile.get(file), raw, `Content drift for ${file} in website/skins-data.js`);

  const v = P.validateSkinIni(raw);
  assert.ok(v.valid, `Invalid skin ${file}: ${v.errors.join('; ')}`);
  assert.ok(P.contrastRatio(v.theme.textColor, v.theme.bgTop) >= 7.0, `Low text contrast in ${file}`);
}

// URL allowlist must pin phunguyen2009/RamRocket on github.com
assert.strictEqual(P.isTrustedGitHubUrl('https://github.com/phunguyen2009/RamRocket/releases/tag/v1.5.2'), true);
assert.strictEqual(P.isTrustedGitHubUrl('https://github.com/otheruser/evilrepo/releases/tag/v1.0.0'), false);
assert.strictEqual(P.isTrustedGitHubUrl('https://objects.githubusercontent.com/some/asset'), true);
assert.strictEqual(P.isTrustedGitHubUrl('http://github.com/phunguyen2009/RamRocket/releases/tag/v1.5.1'), false);

// Compact net rate formatter matches C++ FormatNetRateCompact
assert.strictEqual(P.formatNetRateCompact(0), '0B');
assert.strictEqual(P.formatNetRateCompact(800), '800B');
assert.strictEqual(P.formatNetRateCompact(12 * 1024), '12K');
assert.strictEqual(P.formatNetRateCompact(4500000), '4.3M');
assert.strictEqual(P.formatNetRateCompact(1288490188), '1.2G');

console.log(`Website parity test passed (${diskFiles.length} skins + URL/formatter checks).`);

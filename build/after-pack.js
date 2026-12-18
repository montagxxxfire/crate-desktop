'use strict';
// Ad-hoc signs the macOS app ("codesign --sign -") before the .dmg is made.
// Apple Silicon refuses to run unsigned code, and electron-builder 25 skips
// signing entirely when no Developer ID is configured (identity: null).
// With a real Developer ID, drop identity:null and this hook does nothing.
const { execFileSync } = require('node:child_process');
const path = require('node:path');

exports.default = async function afterPack(ctx) {
  if (ctx.electronPlatformName !== 'darwin') return;
  if (ctx.packager.platformSpecificBuildOptions.identity !== null) return;
  const app = path.join(ctx.appOutDir, `${ctx.packager.appInfo.productFilename}.app`);
  console.log(`  • ad-hoc signing ${app}`);
  execFileSync('codesign', ['--force', '--deep', '--sign', '-', app], { stdio: 'inherit' });
  execFileSync('codesign', ['--verify', '--deep', '--strict', app], { stdio: 'inherit' });
};

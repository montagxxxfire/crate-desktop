#!/bin/bash
# Builds Crate's two Mac installers on your own Mac, for when GitHub has no Mac free.
# Everything stays in ~/Crate build. It installs nothing and changes nothing else.
set -euo pipefail
COMMIT=bf42974c4eb45ed8d3a3b3b1b818d38a6b171a81
NODE=22.12.0; CMAKE=3.31.2
[ "$(uname)" = Darwin ] || { echo "This one is for a Mac."; exit 1; }
if ! xcode-select -p >/dev/null 2>&1; then
  xcode-select --install 2>/dev/null || true
  echo "Your Mac needs Apple's command line tools first. Press Install in the window that opened, wait for it to finish, then run this again."; exit 1
fi
[ "$(df -g "$HOME" | awk 'NR==2{print $4}')" -ge 7 ] || { echo "This needs about 7 GB free. Free some space and run it again."; exit 1; }
B="$HOME/Crate build"; mkdir -p "$B/tools"; cd "$B"
trap 'echo; echo "It stopped before finishing. Copy the last 30 lines above and send them to Claude."' ERR
case "$(uname -m)" in arm64) A=arm64;; *) A=x64;; esac
fetch() { # address, file name, address of the checksums
  [ -f "tools/$2" ] || curl -fL --retry 3 -# -o "tools/$2.part" "$1"
  [ -f "tools/$2" ] || mv "tools/$2.part" "tools/$2"
  want=$(curl -fsSL --retry 3 "$3" | awk -v f="$2" '$2==f{print $1}'); have=$(shasum -a 256 "tools/$2" | awk '{print $1}')
  [ -n "$want" ] && [ "$want" = "$have" ] || { rm -f "tools/$2"; echo "$2 didn't download properly. Run this again."; exit 1; }
}
echo "1 of 4  Getting the build tools"
N="node-v$NODE-darwin-$A"; fetch "https://nodejs.org/dist/v$NODE/$N.tar.gz" "$N.tar.gz" "https://nodejs.org/dist/v$NODE/SHASUMS256.txt"
C="cmake-$CMAKE-macos-universal"; K="https://github.com/Kitware/CMake/releases/download/v$CMAKE"; fetch "$K/$C.tar.gz" "$C.tar.gz" "$K/cmake-$CMAKE-SHA-256.txt"
[ -d "tools/$N" ] || tar -xzf "tools/$N.tar.gz" -C tools; [ -d "tools/$C" ] || tar -xzf "tools/$C.tar.gz" -C tools
export PATH="$B/tools/$N/bin:$B/tools/$C/CMake.app/Contents/bin:$PATH" CSC_IDENTITY_AUTO_DISCOVERY=false npm_config_cache="$B/tools/npm"
echo "2 of 4  Getting Crate's code"
[ -d source/.git ] || git init -q source
cd source; got=
for try in 1 2 3 4 5 6; do
  if git -c http.version=HTTP/1.1 -c http.lowSpeedLimit=1000 -c http.lowSpeedTime=60 fetch -q --depth 1 https://github.com/montagxxxfire/crate-desktop.git "$COMMIT"; then got=1; break; fi
  echo "The connection dropped. Trying again ($try of 6)"; sleep 5
done
[ -n "$got" ] || { echo "Crate's code wouldn't download. Check the internet, turn off any VPN, then run this again."; exit 1; }
git checkout -qf FETCH_HEAD
npm ci --no-audit --no-fund --fetch-retries=5
echo "3 of 4  Building the plug-ins (the slow part)"
npm run build:bridge; npm run build:pocketkit; npm run build:fx; TESTS=1 npm run build:solstice; npm run build:gunfinger
echo "4 of 4  Making the installers"
rm -rf dist; npm run dist:mac
for a in dist/mac-arm64/Crate.app dist/mac/Crate.app; do
  for p in "bridge/Crate Bridge" pocketkit/PocketKit "fx/Crate FX" solstice/Solstice gunfinger/Gunfinger; do ls -d "$a/Contents/Resources/$p.vst3" "$a/Contents/Resources/$p.component" >/dev/null; done
  codesign --verify --deep --strict "$a"
done
mkdir -p "$B/Finished"; cp dist/*.dmg "$B/Finished/"
echo; echo "Done. Your installers:"; ls -lh "$B/Finished"; open "$B/Finished"

#!/usr/bin/env bash
#
# deploy-from-pc.sh — roda no SEU PC. Compila tudo e envia pra Pi.
#
#   1. Cross-compila o DigitalSynth (com HARDWARE_ENABLED) via Nix e faz patchelf.
#   2. Builda o backend (nest) e o frontend (next export).
#   3. rsync de tudo pra ~/synth-stage na Pi.
#
# Depois, na Pi:  sudo bash ~/synth-stage/setup-pi.sh
#
# Uso:
#   scripts/deploy-from-pc.sh <user@pi-host>
#   scripts/deploy-from-pc.sh pi@synth.local
#
set -euo pipefail

if [[ $# -lt 1 ]]; then
  echo "uso: $0 <user@pi-host>   (ex.: pi@synth.local ou pi@192.168.0.114)" >&2
  exit 1
fi
PI="$1"

# Raízes dos dois repos (assume que ficam lado a lado em ~/code).
SYNTH_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"     # digital-synth/
SINTESIS_DIR="$(cd "$SYNTH_DIR/../sintesis" && pwd)"             # ../sintesis/
STAGE="synth-stage"                                              # ~/synth-stage na Pi

echo "==> digital-synth: $SYNTH_DIR"
echo "==> sintesis:      $SINTESIS_DIR"
echo "==> alvo:          $PI:~/$STAGE"

# ── 1. DigitalSynth (cross-compile ARM64 com hardware) ───────────────────────
echo "==> [1/4] cross-compilando DigitalSynth (HARDWARE_ENABLED=1)…"
cd "$SYNTH_DIR"
nix develop -c bash -lc '
  set -euo pipefail
  cmake -S . -B build-pi -DHARDWARE_ENABLED=1
  cmake --build build-pi -j"$(nproc)"
'
BIN="$SYNTH_DIR/build-pi/DigitalSynth_artefacts/DigitalSynth"
test -f "$BIN" || { echo "ERRO: binário não gerado em $BIN" >&2; exit 1; }

echo "==> patchelf (interpretador + rpath pro ambiente da Pi)…"
patchelf --set-interpreter /lib/ld-linux-aarch64.so.1 "$BIN"
patchelf --remove-rpath "$BIN"

# ── 2. Backend (nest build) ──────────────────────────────────────────────────
echo "==> [2/4] buildando backend…"
cd "$SINTESIS_DIR/back"
npm ci
npm run build

# ── 3. Frontend (next export → out/) ─────────────────────────────────────────
echo "==> [3/4] buildando frontend (export estático)…"
cd "$SINTESIS_DIR/front"
npm ci
npm run build
test -d out || { echo "ERRO: export estático não gerado (out/)" >&2; exit 1; }

# ── 4. rsync pra Pi ──────────────────────────────────────────────────────────
echo "==> [4/4] enviando pra $PI…"
ssh "$PI" "mkdir -p ~/$STAGE/back ~/$STAGE/front ~/$STAGE/deploy/nginx"

# binário
rsync -az "$BIN" "$PI:~/$STAGE/DigitalSynth"
# front estático
rsync -az --delete "$SINTESIS_DIR/front/out/" "$PI:~/$STAGE/front/"
# backend: dist + manifests (node_modules é reconstruído NA Pi p/ o ARM64)
rsync -az --delete "$SINTESIS_DIR/back/dist/" "$PI:~/$STAGE/back/dist/"
rsync -az "$SINTESIS_DIR/back/package.json" "$SINTESIS_DIR/back/package-lock.json" \
         "$SINTESIS_DIR/back/.env.example" "$PI:~/$STAGE/back/"
# arquivos de deploy + o próprio setup
rsync -az "$SYNTH_DIR/deploy/digitalsynth.service"          "$PI:~/$STAGE/deploy/"
rsync -az "$SINTESIS_DIR/deploy/sintesis-backend.service"   "$PI:~/$STAGE/deploy/"
rsync -az "$SINTESIS_DIR/deploy/nginx/synth.conf"           "$PI:~/$STAGE/deploy/nginx/"
rsync -az "$SYNTH_DIR/scripts/setup-pi.sh"                  "$PI:~/$STAGE/setup-pi.sh"

echo
echo "✓ Enviado. Agora, NA Pi:"
echo "    sudo bash ~/$STAGE/setup-pi.sh"

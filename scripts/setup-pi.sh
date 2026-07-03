#!/usr/bin/env bash
#
# setup-pi.sh — roda NA Raspberry Pi, com sudo. Idempotente.
#
# Instala dependências, habilita I2C, publica synth.local (mDNS), instala os
# artefatos enviados pelo deploy-from-pc.sh em /opt/synth, cria os serviços
# systemd (synth + backend + nginx) e liga tudo no boot.
#
# Uso:
#   sudo bash ~/synth-stage/setup-pi.sh
#   sudo bash ~/synth-stage/setup-pi.sh --no-harden   # não mexe em serviços do SO
#
set -euo pipefail

# ── contexto ─────────────────────────────────────────────────────────────────
if [[ $EUID -ne 0 ]]; then
  echo "rode com sudo: sudo bash $0" >&2
  exit 1
fi

HARDEN=1
[[ "${1:-}" == "--no-harden" ]] && HARDEN=0

STAGE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"   # ~/synth-stage
APP=/opt/synth
RUN_USER="${SUDO_USER:-pi}"                             # dono do backend/UI
echo "==> stage:    $STAGE"
echo "==> destino:  $APP"
echo "==> usuário:  $RUN_USER"

for f in DigitalSynth back/dist front/index.html \
         deploy/digitalsynth.service deploy/sintesis-backend.service \
         deploy/nginx/synth.conf; do
  test -e "$STAGE/$f" || { echo "ERRO: faltando $STAGE/$f (rode o deploy antes)" >&2; exit 1; }
done

# ── 1. dependências ──────────────────────────────────────────────────────────
echo "==> [1/7] instalando dependências…"
apt-get update -y
# NÃO instale nodejs/npm pelo apt: no Raspberry Pi OS/Debian o pacote npm puxa
# um monte de node-* que conflitam entre si e a instalação falha inteira.
apt-get install -y \
  libasound2 pigpio i2c-tools \
  nginx avahi-daemon \
  build-essential python3 \
  curl ca-certificates gnupg        # build-essential/python3 p/ better-sqlite3;
                                    # curl/gnupg p/ o repositório NodeSource

# Node vem do NodeSource (traz o npm junto) — instala só se faltar ou for < 18.
NEED_NODE=1
if command -v node >/dev/null 2>&1; then
  NODE_MAJOR="$(node -p 'process.versions.node.split(".")[0]' 2>/dev/null || echo 0)"
  [[ "$NODE_MAJOR" -ge 18 ]] && NEED_NODE=0
fi
if [[ "$NEED_NODE" -eq 1 ]]; then
  echo "==> instalando Node LTS do NodeSource…"
  curl -fsSL https://deb.nodesource.com/setup_20.x | bash -
  apt-get install -y nodejs
fi
command -v npm >/dev/null 2>&1 || { echo "ERRO: npm indisponível após instalar Node" >&2; exit 1; }
echo "==> node $(node -v), npm $(npm -v)"

# ── 2. I2C + grupos + hostname/mDNS ──────────────────────────────────────────
echo "==> [2/7] habilitando I2C, grupos e mDNS (synth.local)…"
if command -v raspi-config >/dev/null 2>&1; then
  raspi-config nonint do_i2c 0 || true
fi
usermod -aG audio,i2c,gpio "$RUN_USER" || true

hostnamectl set-hostname synth || true
grep -q '127.0.1.1[[:space:]]\+synth' /etc/hosts || echo "127.0.1.1   synth" >> /etc/hosts
# avahi anuncia o hostname do sistema — precisa REINICIAR pra pegar o novo nome
# (enable --now não reinicia um daemon que o apt já deixou rodando).
systemctl enable avahi-daemon || true
systemctl restart avahi-daemon || true

# O pacote pigpio traz o daemon pigpiod, que costuma vir habilitado e trava
# /var/run/pigpio.pid. Nosso synth usa pigpio em modo biblioteca (gpioInitialise),
# que precisa de posse exclusiva — então desligamos o daemon.
systemctl disable --now pigpiod pigpiod.socket 2>/dev/null || true
rm -f /var/run/pigpio.pid

# ── 3. copiar artefatos ──────────────────────────────────────────────────────
echo "==> [3/7] instalando artefatos em $APP…"
mkdir -p "$APP/back" "$APP/front"
install -m 0755 "$STAGE/DigitalSynth" "$APP/DigitalSynth"

rsync -a --delete "$STAGE/front/"     "$APP/front/"
rsync -a --delete "$STAGE/back/dist/" "$APP/back/dist/"
cp "$STAGE/back/package.json" "$STAGE/back/package-lock.json" "$APP/back/"
mkdir -p "$APP/back/data"

# ── 4. deps nativas do backend (better-sqlite3) NO ARM64 ─────────────────────
echo "==> [4/7] instalando node_modules do backend (compila nativo p/ ARM64)…"
( cd "$APP/back" && npm ci --omit=dev )

# backend/UI pertencem ao RUN_USER (precisa escrever data/sintesis.db); binário fica root
chown -R "$RUN_USER":"$RUN_USER" "$APP/back" "$APP/front"

# ── 5. serviços systemd ──────────────────────────────────────────────────────
echo "==> [5/7] instalando serviços systemd…"
install -m 0644 "$STAGE/deploy/digitalsynth.service" /etc/systemd/system/digitalsynth.service
sed "s/__RUN_USER__/$RUN_USER/g" "$STAGE/deploy/sintesis-backend.service" \
  > /etc/systemd/system/sintesis-backend.service
systemctl daemon-reload
systemctl enable --now digitalsynth.service
systemctl enable --now sintesis-backend.service

# ── 6. nginx (front estático na :80) ─────────────────────────────────────────
echo "==> [6/7] configurando nginx…"
install -m 0644 "$STAGE/deploy/nginx/synth.conf" /etc/nginx/sites-available/synth
ln -sf /etc/nginx/sites-available/synth /etc/nginx/sites-enabled/synth
rm -f /etc/nginx/sites-enabled/default
nginx -t
systemctl enable --now nginx
systemctl reload nginx

# ── 7. hardening headless (desativa módulos que não usamos) ──────────────────
if [[ "$HARDEN" -eq 1 ]]; then
  echo "==> [7/7] hardening headless (use --no-harden pra pular)…"
  # boot em console, sem desktop gráfico
  systemctl set-default multi-user.target || true
  # serviços que um synth headless não usa (ignora os que não existem)
  for svc in bluetooth hciuart triggerhappy ModemManager cups cups-browsed; do
    systemctl disable --now "$svc" 2>/dev/null || true
  done
  # Wi-Fi sem power-save (evita picos de latência no WS/OSC)
  iw dev wlan0 set power_save off 2>/dev/null || true
else
  echo "==> [7/7] hardening pulado (--no-harden)."
fi

# ── fim ──────────────────────────────────────────────────────────────────────
IP="$(hostname -I 2>/dev/null | awk '{print $1}')"
echo
echo "✓ Pronto. Abra no navegador de qualquer aparelho da rede:"
echo "    http://synth.local        (ou http://$IP se o mDNS falhar)"
echo
echo "Status:  systemctl status digitalsynth sintesis-backend nginx"
echo "Logs:    journalctl -u digitalsynth -f"

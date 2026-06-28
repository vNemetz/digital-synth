# Digital Synth

Headless JUCE-based digital synthesizer for Raspberry Pi/Linux. The synth runs on the Raspberry Pi, produces audio through ALSA, receives remote control messages over OSC from the Sintesis backend, and can still use a physical MIDI keyboard when one is connected.

The intended setup is:

```text
Sintesis frontend on your PC
        |
        | WebSocket / REST
        v
Sintesis backend on your PC
        |
        | OSC over LAN / UDP
        v
DigitalSynth on Raspberry Pi
        |
        v
ALSA audio output
```

## Current Capabilities

- Headless console app; no GUI runtime.
- Polyphonic voice engine.
- Two oscillators per voice.
- Runtime OSC control for notes, waveform, volume, amplitude ADSR, and low-pass filter parameters.
- Low-pass filter with cutoff, resonance, envelope depth, and filter ADSR.
- Physical MIDI input still works alongside OSC.
- OSC feedback sender scaffold exists for future physical knobs/potentiometers.

## OSC Ports

Default OSC layout:

```text
Backend PC -> Raspberry Pi synth: UDP 57120
Raspberry Pi synth -> Backend PC: UDP 57121
```

The synth listens on `SYNTH_OSC_LISTEN_PORT`, defaulting to `57120`.

The synth can send feedback to `BACKEND_OSC_HOST:BACKEND_OSC_PORT`, defaulting to `127.0.0.1:57121` if not configured.

## OSC Messages

The backend sends these messages to the synth:

```text
/synth/note/on              int midiNote
/synth/note/off             int midiNote
/synth/volume               float 0.0-1.0
/synth/waveform             string "sine" | "square" | "sawtooth" | "triangle"
/synth/adsr/attack          float milliseconds
/synth/adsr/decay           float milliseconds
/synth/adsr/sustain         float 0.0-1.0
/synth/adsr/release         float milliseconds
/synth/filter/type          string "lowpass" | "none"
/synth/filter/cutoff        float Hz
/synth/filter/res           float 0.0-1.0
/synth/filter/envDepth      float Hz
/synth/filter/adsr/attack   float milliseconds
/synth/filter/adsr/decay    float milliseconds
/synth/filter/adsr/sustain  float 0.0-1.0
/synth/filter/adsr/release  float milliseconds
```

The synth feedback path uses:

```text
/synth/state                string JSON partial synth state
```

## Prerequisites

### Raspberry Pi / Debian / Ubuntu

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libasound2-dev libcurl4-openssl-dev
```

Useful troubleshooting tools:

```bash
sudo apt install -y tcpdump alsa-utils iproute2
```

### Nix Cross-Compilation Host

This project uses a Nix flake for cross-compiling to `aarch64-linux`.

You need flakes enabled and QEMU `binfmt` configured so CMake can run ARM64 build helpers when needed:

```nix
boot.binfmt.emulatedSystems = [ "aarch64-linux" ];
boot.binfmt.registrations."aarch64-linux".fixBinary = true;
```

On non-NixOS systems, install QEMU/binfmt first:

```bash
sudo apt update
sudo apt install -y qemu-user-static binfmt-support
```

Entering the cross environment can take a while the first time because it pulls/builds a full ARM64 toolchain and target library closure.

## Clone

This repository uses JUCE as a git submodule.

```bash
git clone --recurse-submodules git@github.com:vNemetz/digital-synth.git
cd digital-synth
```

If you cloned without submodules:

```bash
git submodule update --init --recursive
```

Do not try to build with an empty `JUCE/` directory. Check:

```bash
test -f JUCE/CMakeLists.txt && echo "JUCE OK"
```

## Build

### Cross-Compile for Raspberry Pi

Enter the Nix shell from the repository root:

```bash
nix develop -c fish
```

or with bash:

```bash
nix develop -c bash
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
```

The binary is generated at:

```text
build/DigitalSynth_artefacts/DigitalSynth
```

### Local Linux Build

For a same-machine Linux build:

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
```

## Deploy to Raspberry Pi

If cross-compiled through Nix, patch the binary before copying it to the Pi:

```bash
patchelf --set-interpreter /lib/ld-linux-aarch64.so.1 build/DigitalSynth_artefacts/DigitalSynth
patchelf --remove-rpath build/DigitalSynth_artefacts/DigitalSynth
```

Copy to the Pi:

```bash
scp build/DigitalSynth_artefacts/DigitalSynth pi@<RASPBERRY_PI_IP>:~/
```

Example:

```bash
scp build/DigitalSynth_artefacts/DigitalSynth pi@192.168.0.114:~/
```

On the Pi:

```bash
chmod +x ~/DigitalSynth
```

## Run With Sintesis Backend

You need two IP addresses:

- Raspberry Pi IP: run `hostname -I` on the Pi.
- Backend PC IP: run `hostname -I` or `ip -br addr` on your PC.

### On Your PC: Backend `.env`

In `sintesis/back/.env`:

```env
SYNTH_OSC_HOST=<RASPBERRY_PI_IP>
SYNTH_OSC_PORT=57120
BACKEND_OSC_PORT=57121
```

Example:

```env
SYNTH_OSC_HOST=192.168.0.114
SYNTH_OSC_PORT=57120
BACKEND_OSC_PORT=57121
```

Start backend from `sintesis/back`:

```bash
npm run start:dev
```

Expected backend log:

```text
OSC client pronto → 192.168.0.114:57120
OSC server ouvindo em :57121
```

If it logs `127.0.0.1:57120`, the backend is not reading `.env` or you started it from the wrong directory.

### On The Raspberry Pi: Synth

Run the synth with the backend PC IP:

```bash
SYNTH_OSC_LISTEN_PORT=57120 \
BACKEND_OSC_HOST=<BACKEND_PC_IP> \
BACKEND_OSC_PORT=57121 \
./DigitalSynth
```

Example:

```bash
SYNTH_OSC_LISTEN_PORT=57120 \
BACKEND_OSC_HOST=192.168.0.12 \
BACKEND_OSC_PORT=57121 \
./DigitalSynth
```

Expected synth log:

```text
OSC receiver listening on port 57120
OSC feedback target 192.168.0.12:57121
Polyphonic Synth is running. MIDI and OSC are enabled. Press Enter to stop.
```

### Run Order

Recommended order:

1. Start `sintesis/back` on your PC.
2. Start `DigitalSynth` on the Raspberry Pi.
3. Start `sintesis/front` on your PC.
4. Open the frontend and play notes or move sliders.

## Prove Communication Works

### 1. Frontend To Backend

Open browser DevTools:

```text
Network -> WS -> Frames
```

Moving sliders or pressing notes should send WebSocket frames like:

```json
{"type":"note_on","payload":{"note":60}}
```

Backend should log:

```text
WS ← note_on
OSC → /synth/note/on 60
```

### 2. Backend To Pi Network

On the Pi, while the synth is running:

```bash
sudo tcpdump -ni any udp port 57120
```

Press a note in the frontend. You should see packets like:

```text
IP <BACKEND_PC_IP>.<port> > <RASPBERRY_PI_IP>.57120: UDP
```

If packets show up, the backend is sending to the Pi correctly.

### 3. Pi OSC Receiver

With a current binary, the synth logs received OSC messages:

```text
OSC <- /synth/note/on (1 arg(s))
OSC <- /synth/note/off (1 arg(s))
```

If `tcpdump` shows packets but the synth does not log `OSC <-`, rebuild and redeploy the latest binary.

### 4. Direct OSC Test From PC

From `sintesis/back` on your PC:

```bash
node -e "const {Client}=require('node-osc'); const c=new Client('<RASPBERRY_PI_IP>',57120); c.send('/synth/note/on',60); setTimeout(()=>c.send('/synth/note/off',60),1000); setTimeout(()=>c.close(),1500)"
```

Expected on the Pi:

```text
OSC <- /synth/note/on (1 arg(s))
OSC <- /synth/note/off (1 arg(s))
```

## Prove Audio Works

Before blaming OSC, confirm the Pi audio path works:

```bash
speaker-test -t sine -f 440 -c 2
```

List audio devices:

```bash
aplay -l
```

Check user permissions:

```bash
groups
```

If your user is not in `audio`:

```bash
sudo usermod -a -G audio $USER
```

Then log out and back in.

## Troubleshooting

### Backend Logs `127.0.0.1:57120`

The backend is sending OSC to itself, not the Pi.

Fix `sintesis/back/.env`:

```env
SYNTH_OSC_HOST=<RASPBERRY_PI_IP>
SYNTH_OSC_PORT=57120
BACKEND_OSC_PORT=57121
```

Then restart backend from `sintesis/back`.

### Frontend Sends Nothing

WebSocket traffic does not appear as regular `fetch` or XHR calls. Check:

```text
DevTools -> Network -> WS -> Frames
```

The frontend also logs WebSocket send/receive events in the browser console.

### Backend Sends OSC But Pi Has No Sound

Check communication in this order:

```bash
# On Pi
ss -lunp | grep 57120
sudo tcpdump -ni any udp port 57120
```

If packets arrive but there is no `OSC <- ...` log, the Pi is likely running an old binary.

If `OSC <- ...` appears but no sound plays, debug audio output with `speaker-test`.

### `ufw` Is Not Found

That is fine. `ufw` is only one possible firewall frontend. If it is not installed, skip those commands unless you know another firewall is active.

### `No route to host` Or Cannot SSH/SCP

Check the Pi IP directly on the Pi:

```bash
hostname -I
ip -br addr
```

Ignore Docker-style addresses like `172.17.0.1`. Use the LAN `wlan0`/`eth0` address, usually `192.168.x.x`.

### Wi-Fi Networks Do Not Show On Pi

Common fixes:

```bash
sudo rfkill unblock all
sudo raspi-config nonint do_wifi_country BR
```

Then reconnect Wi-Fi or reboot.

### `required file not found` On Raspberry Pi

The cross-compiled binary probably still points to a Nix store dynamic linker. Patch it before copying:

```bash
patchelf --set-interpreter /lib/ld-linux-aarch64.so.1 build/DigitalSynth_artefacts/DigitalSynth
patchelf --remove-rpath build/DigitalSynth_artefacts/DigitalSynth
```

### `cannot execute binary file`

You copied a binary for the wrong architecture or are trying to run the ARM64 binary on your x86 host.

Check:

```bash
file DigitalSynth
uname -m
```

### `nix develop -c fish` Takes A Long Time

This is expected on first run because the flake is a Raspberry Pi cross-compilation environment. It may download/build target toolchains and JUCE-related dependencies.

### OSC Packets Arrive But Handler Does Not Run

The synth OSC receiver must use a headless-safe callback. The current code uses JUCE's realtime OSC callback path so it does not depend on a GUI/message loop.

If this regresses, symptoms are:

- `tcpdump` shows UDP packets on port `57120`.
- The synth prints no `OSC <- ...` messages.

### What Not To Do

- Do not set backend `SYNTH_OSC_HOST=127.0.0.1` when backend and synth run on different machines.
- Do not use the Docker bridge IP `172.17.0.1` as the Pi IP.
- Do not assume WebSocket messages show up as normal network requests; inspect WS frames.
- Do not debug synth sound before proving Pi audio works with `speaker-test`.
- Do not run an old copied binary after changing OSC code; rebuild and `scp` again.
- Do not build with an empty `JUCE/` submodule.

## Quick Happy Path

On your PC:

```bash
cd sintesis/back
cat > .env <<EOF_BACK
SYNTH_OSC_HOST=<RASPBERRY_PI_IP>
SYNTH_OSC_PORT=57120
BACKEND_OSC_PORT=57121
EOF_BACK
npm run start:dev
```

On the Pi:

```bash
SYNTH_OSC_LISTEN_PORT=57120 \
BACKEND_OSC_HOST=<BACKEND_PC_IP> \
BACKEND_OSC_PORT=57121 \
./DigitalSynth
```

On your PC, frontend:

```bash
cd sintesis/front
npm run dev -- -p 3001
```

Open:

```text
http://localhost:3001
```

Press a key. You want to see:

```text
Browser console: [Sintesis WS] send ...
Backend: WS ← note_on, OSC → /synth/note/on ...
Pi: OSC <- /synth/note/on ...
Audio: note plays
```

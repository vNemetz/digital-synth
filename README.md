# Digital Synth

Simple headless JUCE-based console synth for Raspberry Pi and Linux. It prompts you to select a waveform (Sine, Square, Sawtooth, Triangle, or White Noise) and plays it at 432.0Hz directly through the system's ALSA audio device.

## Prerequisites

Since this is configured as a strict console app (`JUCE_USE_X11=0`, `JUCE_WEB_BROWSER=0`), you don't need heavy GUI or WebKit libraries anymore.

**Standard Linux (Debian/Ubuntu/Raspberry Pi OS):**

- C++ compiler (GCC or Clang)
- CMake 3.15+
- pkg-config
- ALSA development files
- libcurl

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libasound2-dev libcurl4-openssl-dev
```

**For the grown men's distro (NixOS - Cross-compilation for Raspberry Pi):**
You must have flakes enabled and QEMU `binfmt` configured for ARM 64-bit emulation in your `configuration.nix` (required to build the internal `juceaide` tool):

```nix
boot.binfmt.emulatedSystems = [ "aarch64-linux" ];
boot.binfmt.registrations."aarch64-linux".fixBinary = true;
```

**For the "kiddie distros" (Ubuntu / Debian / WSL2 via Nix):**
If you don't use NixOS but want to cross-compile to the Raspberry Pi using our declarative environment, you can install the Nix package manager on top of your current system.

1. Install the QEMU emulator so the Nix compiler can run the ARM64 `juceaide` tool locally:

```bash
sudo apt update
sudo apt install qemu-user-static binfmt-support
```

1. Install the Nix package manager (with Flakes enabled by default):

```bash
curl --proto '=https' --tlsv1.2 -sSf -L https://install.determinate.systems/nix | sh -s -- install
```

_(Restart your terminal after installation)._

## Clone

This repository uses JUCE as a git submodule. We are currently targeting JUCE 7 for maximum compiler compatibility.

```bash
git clone --recurse-submodules git@github.com:vNemetz/digital-synth.git
cd digital-synth
```

If you already cloned without submodules:

```bash
git submodule update --init --recursive
```

## Build

### Local Build (Standard Linux)

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
```

### Cross-Compilation for Raspberry Pi (NixOS / Ubuntu via Nix Flakes)

Enter the flake development environment. If you use fish, run `nix develop -c fish`. For standard bash users:

```bash
nix develop -c bash
```

Generate the build files and compile:

```bash
mkdir build && cd build
cmake ..
cmake --build . -j$(nproc)
```

## Deployment to Raspberry Pi (If Cross-Compiled via Nix)

Because Nix injects absolute `/nix/store/` paths into the binaries, you must patch the executable to use the standard Raspberry Pi OS linker and libraries before transferring it.

1. **Patch the binary (Run on your host machine):**

```bash
# Get patchelf temporarily if you don't have it
nix shell nixpkgs#patchelf

# Inside your build directory:
patchelf --set-interpreter /lib/ld-linux-aarch64.so.1 DigitalSynth_artefacts/Release/DigitalSynth
patchelf --remove-rpath DigitalSynth_artefacts/Release/DigitalSynth
```

1. **Transfer via SSH:**

```bash
scp DigitalSynth_artefacts/Release/DigitalSynth pi@<RASPBERRY_IP>:~/
```

## Run

Run the generated executable:

```bash
./DigitalSynth
```

## Troubleshooting

- **`cannot execute binary file` on Host during CMake:** Make sure you have `binfmt` emulation for `aarch64-linux` properly set up in your NixOS config or installed via `qemu-user-static`. CMake needs to run `juceaide` during the build process.
- **`required file not found` on Raspberry Pi:** You forgot to run the `patchelf` step. The binary is looking for the Nix store linker.
- **No Sound / ALSA Initialization Errors:** Ensure your user on the Raspberry Pi is part of the `audio` group: `sudo usermod -a -G audio $USER` (requires a re-login). Use `aplay -l` on the Pi to check your available sound cards.

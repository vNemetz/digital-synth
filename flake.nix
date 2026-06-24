{
  description = "Cross-compile JUCE Headless Synth para aarch64";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-23.05";
  };

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      crossPkgs = pkgs.pkgsCross.aarch64-multiplatform;

      pigpio-cross = crossPkgs.stdenv.mkDerivation {
        pname = "pigpio";
        version = "79";
        src = pkgs.fetchFromGitHub {
          owner = "joan2937";
          repo  = "pigpio";
          rev   = "v79";
          sha256 = "sha256-Z+SwUlBbtWtnbjTe0IghR3gIKS43ZziN0amYtmXy7HE=";
        };
        buildPhase = ''
          make CROSS_PREFIX=${crossPkgs.stdenv.cc.targetPrefix} \
               CC=${crossPkgs.stdenv.cc.targetPrefix}gcc \
               prefix=$out
        '';
        installPhase = ''
          mkdir -p $out/lib $out/include
          cp libpigpio.so $out/lib/
          cp libpigpiod_if.so $out/lib/
          cp libpigpiod_if2.so $out/lib/
          cp pigpio.h $out/include/
          cp pigpiod_if.h $out/include/
          cp pigpiod_if2.h $out/include/
        '';
      };
    in
    {
      devShells.${system}.default = crossPkgs.mkShell {
        nativeBuildInputs = with pkgs; [
          cmake
          pkg-config
          patchelf
          xorg.libX11
          xorg.libXext
          xorg.libXcursor
          xorg.libXinerama
          xorg.libXrandr
          fontconfig
          freetype
        ];

        buildInputs = with crossPkgs; [
          alsa-lib
          curl
          xorg.libX11
          xorg.libXext
          xorg.libXcursor
          xorg.libXinerama
          xorg.libXrandr
          fontconfig
          freetype
          i2c-tools
          pigpio-cross
        ];
      };
    };
}

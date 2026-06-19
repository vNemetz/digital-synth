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
        ];
      };
    };
}

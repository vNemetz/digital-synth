{
  description = "Cross-compile JUCE Headless Synth para aarch64";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-22.11";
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
        # nativeBuildInputs rodam na máquina host (x86_64)
        nativeBuildInputs = with pkgs; [
          cmake
          pkg-config
          patchelf
          # Dependências gráficas necessárias para compilar o 'juceaide' no host
          xorg.libX11
          xorg.libXext
          xorg.libXcursor
          xorg.libXinerama
          xorg.libXrandr
          fontconfig
          freetype
        ];

        # buildInputs são as bibliotecas da máquina alvo (aarch64)
        buildInputs = with crossPkgs; [
          alsa-lib
          curl

          # Incluídos no target para satisfazer validações de módulo do JUCE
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

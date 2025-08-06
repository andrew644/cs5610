{ pkgs ? import <nixpkgs> {} }:

pkgs.stdenv.mkDerivation {
  name = "cs5610-devshell";

  nativeBuildInputs = with pkgs; [
    gcc14
    meson ninja pkg-config
  ];

  buildInputs = with pkgs; [
    glfw
    assimp
    libGL
    xorg.libX11
    xorg.libXrandr
    xorg.libXi
    xorg.libXxf86vm
    xorg.libXcursor
    glm
  ];

  shellHook = ''
    echo "Entering development shell with GCC 14 and complete headers"
  '';
}


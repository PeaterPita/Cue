{
  lib,
  stdenv,
  meson,
  ninja,
  pkg-config,

  wayland,
  wayland-scanner,
  wayland-protocols,
  wlr-protocols,
  systemd,
}:

stdenv.mkDerivation {
  pname = "cue";
  version = "1.26.11.0";
  src = ../.;

  nativeBuildInputs = [
    meson
    ninja
    pkg-config
    wayland-scanner
  ];

  buildInputs = [
    wayland
    wayland-protocols
    wlr-protocols
    systemd
  ];

  doCheck = true;

  meta = {
    homepage = "https://github.com/PeaterPita/Cue";
    description = "";
    mainProgram = "cue";
    platforms = lib.platforms.linux;
  };
}

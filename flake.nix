{
  description = "Cococry wayland task manager";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
      };
    in
    {

      devShells.${system}.default = pkgs.mkShell {

        nativeBuildInputs = with pkgs; [
          pkg-config
          wayland-scanner
          meson
          ninja
        ];

        buildInputs = with pkgs; [
          wayland
          wayland-protocols
          wlr-protocols
          systemd
        ];
      };
    };
}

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
      packages.${system} = rec {
        cue = pkgs.callPackage ./nix { };
        default = cue;
      };

      homeManagerModules = rec {
        cue = import ./nix/hm.nix { package = self.packages.${pkgs.stdenv.hostPlatform.system}.cue; };
        default = cue;
      };

      devShells.${system}.default = pkgs.mkShell { inputsFrom = [ self.packages.${system}.cue ]; };
    };
}

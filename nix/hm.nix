{ package }:
{
  config,
  lib,
  ...
}:

let
  cfg = config.services.cue;
in
{
  options.services.cue = {
    enable = lib.mkEnableOption "Cue";
    package = lib.mkOption {
      type = lib.types.package;
      default = package;
    };

    ## TODO: Fill in config options
    ## TODO: Unchecked / extra-config. A block of config not validated by nix to allow anything to be passed.

  };

  config = lib.mkIf cfg.enable {
    home.packages = [ cfg.package ];
    ## TODO: Systemd service
  };
}

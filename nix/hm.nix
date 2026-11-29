{ package }:
{
  config,
  lib,
  pkgs,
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
    config = lib.mkOption {
      type = lib.types.nullOr lib.types.attrs;
      default = null;
      description = "Conifguration options for Cue.";
    };

    ## TODO: Unchecked / extra-config. A block of config not validated by nix to allow anything to be passed.
    # extraConfig = lib.mkOption {
    #   type = lib.types.nullOr lib.types.str;
    #   default = null;
    #   description = "Additional Configuration for Cue. The value of this option is not checked by nix.";
    # };
    #
  };

  config = lib.mkIf cfg.enable {
    home.packages = [ cfg.package ];

    xdg.configFile = lib.mkIf (cfg.config != null) {
      "cue/config.toml".source = (pkgs.formats.toml { }).generate "cue.toml" cfg.config;
    };

    ## TODO: Systemd service
    systemd.user.services.cue = {
      Unit = {
        Description = "Cue";
        After = [ "graphical-session.target" ];
        X-Restart-Triggers = lib.optional (
          cfg.config != null
        ) config.xdg.configFile."cue/config.toml".source;
      };

      Service = {
        ExecStart = lib.getExe cfg.package;
        Restart = "on-failure";
        RestartSec = 5;
      };
      Install.WantedBy = [ "graphical-session.target" ];
    };
  };
}

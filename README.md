<div align="center">
    <picture>
        <img src="assets/Cue.svg"/>
    </picture>
    <h1> Cue </h1>
</div>

> [!NOTE]
> Hand-Crafted Slop


## Installation / Usage
> [!WARNING]
> In-Progress

<details>
<summary> Nix-Flake Users </summary>

The flake provided in this repository contains both a package declaration; along with a home manager module.


Add the Cue Flake Input 
```nix 
cue = {
    url = "github:PeaterPita/Cue";
    inputs.nixpkgs.follows = "nixpkgs";
};
```

Now cue can either be used through the package, or the HM module. Below are both options 

1. HM Module (Recommended)

```nix 
# The module first needs importing
imports = [inputs.cue.homeManagerModules.cue];
# ...

services.cue = {
    enable = true;
    package = ...;
    config = {...};
    extraConfig = ''

    '';
};
```

For the remaining configuration options see. [Configuration](#configuration)


2. Standard Package 

> [!WARNING]  
> Using the Home manager module is preferred due to the systemd service declaration and configuration options.     
> If you decide to use the raw package please note invoking Cue, and writing the configurations is up to you.

<!-- TODO: Finish -->


</details>


## Configuration 
> [!WARNING]
> In-Progress


<!-- TODO: None of this is actually implemented yet -->

Cue can be configured through simple TOML file(s), and will search XDG_CONFIG_HOME for a `config.toml`.     
If a config file cannot be found, and one is not passed in through the `-c` flag; Cue will default to the below configuration:
```toml

mode = "timer";

```


For all possible configuration options see the [Example Config](./config.example.toml)


## Development
This project uses a Nix Flake to provide a Devshell for development. Enter this shell using 
```bash 
cd cue
nix develop .
```

Additional Third-Party files can be found in the [include](./include/) directory. And are published under their own licenses.


## Resources 
- [The Wayland Book](https://wayland-book.com/)
- [Wayland.App zwlr_layer_shell_v1](https://wayland.app/protocols/wlr-layer-shell-unstable-v1)
- [Freedesktop sd_bus_message_read](https://www.freedesktop.org/software/systemd/man/latest/sd_bus_message_read.html)

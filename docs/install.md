# Installation

Wrong Boot ships as packages for Debian, Ubuntu, Arch Linux and NixOS. Every other distribution builds it from source.

You need **root** on the machine and the headers for your running kernel (`linux-headers` on Arch, `linux-headers-$(uname -r)` on Debian and Ubuntu). Kernels built with BTF (Arch, Fedora and recent Ubuntu) also need `pahole` (`dwarves` on Debian and Ubuntu).

## Configuration

Configuration has two parts and they stay apart on purpose.

| Part | What it holds | Where it lives | Secret |
|---|---|---|---|
| **Build profile** | Triggers compiled into the module | `.config` (Kconfig) | No |
| **Load parameters** | Phrase, USB rules, network matches and payload path | `/etc/wrong8007/wrong8007.conf` with mode `0600` | Yes |

Nothing secret is compiled into the module or written to the source tree.

`exec` is required. It's the **absolute canonical path** to an executable file. The kernel runs that file directly without a shell. The executable runs with root privileges.

Scripts need _shebang_ and the payload takes no arguments. The other options arm the [triggers](triggers/README.md). `configs/wrong8007.conf.example` shows every option.

> [!IMPORTANT]
> Keep the parameters out of `/etc/modprobe.d`. Initramfs tools copy that directory into the boot image. The image is often readable by every user and `/boot` is usually left unencrypted.

## Debian and Ubuntu

Download `wrong8007-dkms` and `wrong8007-utils` from the [latest release](https://github.com/0x48piraj/wrong8007/releases/latest), then install them with the headers of your running kernel:

```bash
sudo apt install linux-headers-$(uname -r) ./wrong8007-dkms_*_all.deb ./wrong8007-utils_*.deb
```

DKMS builds the module now and again for every kernel you install later. The packages work on Debian 12 and Ubuntu 22.04 or newer.

Continue with [the parameters](#write-the-parameters-for-a-package).

## Arch Linux

Build and install the packages from the PKGBUILD in this repository. pacman then builds the module for every installed kernel that has its headers:

```bash
cd packaging/arch
makepkg -si
```

Continue with [the parameters](#write-the-parameters-for-a-package).

### Write the parameters for a package

The packages install the parameter template under `/usr/share/wrong8007`. Copy it in place (readable by root only):

```bash
sudo install -m 0600 /usr/share/wrong8007/wrong8007.conf.example /etc/wrong8007/wrong8007.conf
```

Fill it in:

```bash
sudoedit /etc/wrong8007/wrong8007.conf
```

Then [check the parameters and load the module](#check-parameters) the way a DKMS installation does.

## NixOS

Add the flake to your system configuration and enable the service:

```nix
{
  inputs.wrong8007.url = "github:0x48piraj/wrong8007";

  outputs = { nixpkgs, wrong8007, ... }: {
    nixosConfigurations.host = nixpkgs.lib.nixosSystem {
      modules = [
        wrong8007.nixosModules.default
        { services.wrong8007.enable = true; }
      ];
    };
  };
}
```

`services.wrong8007.triggers` selects the compiled-in triggers and `services.wrong8007.afterNetwork` orders the service after the network for the heartbeat. Write the parameter file yourself or with a secrets manager. It must stay out of the Nix store. Reboot after the first rebuild.

## Build from source

### 1. Build the module

Clone the repository:

```bash
git clone https://github.com/0x48piraj/wrong8007.git
cd wrong8007/
```

Build it with every trigger:

```bash
make
```

Run `make menuconfig` to compile in only the triggers you use. Needs [Kconfiglib](https://github.com/ulfalizer/Kconfiglib) (`pip install kconfiglib`). Editing `.config` and running `make` works too (`make defconfig` writes one with every trigger). A trigger you leave out adds no code to your kernel.

### 2. Write the parameters

Install the parameter template (readable by root only):

```bash
make params-init
```

Fill it in:

```bash
sudoedit /etc/wrong8007/wrong8007.conf
```

Check it against your build:

```bash
make params-check
```

`params-check` refuses anything the kernel would reject or quietly ignore. That covers unknown names, values for triggers that aren't compiled in and a configuration that arms no trigger.

The check reads the triggers from the module `make` built. A trigger whose kernel subsystem is missing is left out of that module with a warning during the build. Its parameters then fail the check. Before the first build the check goes by `.config`.

### 3. Install and load

Install the module:

```bash
make install
```

Load it:

```bash
make load-installed
```

It checks the parameters against the installed module and runs `modprobe -C /etc/wrong8007/wrong8007.conf wrong8007`. A plain `modprobe wrong8007` reads no parameters and the module refuses to load.

`make load` loads the module you just built without installing it. It's meant for development. It passes the parameters on the `insmod` command line where other users can briefly see them in the process list.

### Unload and uninstall

Unload the module:

```bash
make remove
```

Remove the installed module:

```bash
make uninstall
```

## Install with DKMS

DKMS rebuilds the module whenever you install a new kernel.

Install `dkms` then run:

```bash
make dkms-install
```

This installs the source under `/usr/src/wrong8007-<version>` and places `wrong8007-params` and `wrong8007.service` under `/usr/local`.

**Build profiles:** DKMS builds every trigger by default. To select your own, copy a build profile to `/etc/wrong8007/build.config` (`.config` works too).

DKMS picks it up on the next build. Run `make dkms-install` again to rebuild right away.

### Check parameters

```bash
sudo wrong8007-params check
```

### Load now and on boot

```bash
sudo systemctl enable --now wrong8007
```

The service validates the parameters then loads the module with:

```bash
modprobe -C /etc/wrong8007/wrong8007.conf wrong8007
```

Order the service after the network when you use the [heartbeat](triggers/network.md#heartbeat). Run `sudo systemctl edit wrong8007` and add:

```ini
[Unit]
Wants=network-online.target
After=network-online.target
```

Stop the service to unload the module:

```bash
sudo systemctl stop wrong8007
```

> [!IMPORTANT]
> **Secure Boot:** Debian, Ubuntu and Fedora load the module only after you enroll the DKMS signing key once. [Secure Boot](secure-boot.md) shows how.

### Uninstall

```bash
make dkms-uninstall
```

The parameter configuration is left in place.

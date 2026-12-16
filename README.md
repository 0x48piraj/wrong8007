# Wrong Boot

<p align="center">
  <a href="https://www.bestpractices.dev/projects/17091"><img src="https://www.bestpractices.dev/projects/17091/badge" alt="OpenSSF Best Practices"></a>
  <a href="https://scorecard.dev/viewer/?uri=github.com/0x48piraj/wrong8007"><img src="https://api.scorecard.dev/projects/github.com/0x48piraj/wrong8007/badge" alt="OpenSSF Scorecard"></a>
  <a href="https://github.com/0x48piraj/wrong8007/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/0x48piraj/wrong8007/build.yml?branch=master&amp;label=build" alt="Build"></a>
  <a href="https://github.com/0x48piraj/wrong8007/actions/workflows/codeql.yml"><img src="https://img.shields.io/github/actions/workflow/status/0x48piraj/wrong8007/codeql.yml?branch=master&amp;label=CodeQL" alt="CodeQL"></a>
  <a href="https://github.com/0x48piraj/wrong8007/releases/latest"><img src="https://img.shields.io/github/v/release/0x48piraj/wrong8007?label=release" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/0x48piraj/wrong8007" alt="License"></a>
</p>

**Wrong Boot** (*codename: `wrong8007`*) is a **programmable dead man's switch** for Linux, triggered by events observed inside the kernel.

Inspired by the [USBKill](https://github.com/hephaest0s/usbkill) project from 2015, Wrong Boot rethinks the idea as a modular Linux kernel module. Triggers are independent of execution, allowing the same core to support different activation mechanisms while leaving payloads entirely user-defined.

This project was revisited and expanded in memory of **[Mark Klein](https://en.wikipedia.org/wiki/Mark_Klein)** (May 2, 1945 - March 8, 2025), the AT&T technician who, in 2006, revealed the existence of warrantless mass surveillance (Secrets of [Room 641A](https://en.wikipedia.org/wiki/Room_641A)) by the NSA.

Systems can be seized, inspected, or tampered with in seconds. By then, the opportunity to decide may already be gone. What remains is the decision you made *beforehand*.

Wrong Boot exists for those situations. It monitors predefined conditions from within the kernel and executes the response you chose _before that moment arrived_.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/0x48piraj/wrong8007/master/docs/demo-still.png">
    <source type="image/avif" srcset="https://raw.githubusercontent.com/0x48piraj/wrong8007/master/docs/demo.avif">
    <img alt="Wrong Boot demo: install the package on Debian, arm the network trigger, send the packet from another machine, the kernel log shows the match and the payload powers the box off" src="https://raw.githubusercontent.com/0x48piraj/wrong8007/master/docs/demo-still.png" width="100%">
  </picture>
</p>

<p align="center">
  <a href="#usage">Installation</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/triggers/README.md">Triggers</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/security-model.md">Security model</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/manifesto.md">Philosophy</a>
</p>

* **Kernel-space monitoring**: Trigger conditions are evaluated directly by kernel subsystem hooks rather than by a userspace polling daemon.
* **Pluggable trigger framework**: Phrase detection, USB events, network packets, power supply changes all extendable by design.
* **Operator-defined execution**: Run any script or binary, from data wipes to custom logic.
* **Fail-closed design**: Invalid configurations prevent module load rather than causing undefined behavior.

## Design

Wrong Boot separates trigger detection from execution. Triggers only report that a condition has been met; the core decides *whether* and *when* execution occurs. This separation keeps trigger implementations simple and execution behavior consistent.

Further design rationale is documented in the [design philosophy](docs/manifesto.md). The project's trust boundaries and security assumptions are described in the [security model](docs/security-model.md).

## Usage

You need **root** on the machine and the headers for your running kernel (`linux-headers` on Arch, `linux-headers-$(uname -r)` on Debian and Ubuntu). Kernels built with BTF (Arch, Fedora and recent Ubuntu) also need `pahole` (`dwarves` on Debian and Ubuntu).

Configuration has two parts and they stay apart on purpose.

| Part | What it holds | Where it lives | Secret |
|---|---|---|---|
| **Build profile** | Triggers compiled into the module | `.config` (Kconfig) | No |
| **Load parameters** | Phrase, USB rules, network matches and payload path | `/etc/wrong8007/wrong8007.conf` with mode `0600` | Yes |

Nothing secret is compiled into the module or written to the source tree.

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

`exec` is required. It's the **absolute canonical path** to an executable file. The kernel runs that file directly without a shell. The executable runs with root privileges.

Scripts need _shebang_ and the payload takes no arguments. The other options arm the triggers below. `configs/wrong8007.conf.example` shows every option.

`params-check` refuses anything the kernel would reject or quietly ignore. That covers unknown names, values for triggers that aren't compiled in and a configuration that arms no trigger.

The check reads the triggers from the module `make` built. A trigger whose kernel subsystem is missing is left out of that module with a warning during the build. Its parameters then fail the check. Before the first build the check goes by `.config`.

> [!IMPORTANT]
> Keep the parameters out of `/etc/modprobe.d`. Initramfs tools copy that directory into the boot image. The image is often readable by every user and `/boot` is usually left unencrypted.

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

### Arch Linux

Build and install the packages from the PKGBUILD in this repository. pacman then builds the module for every installed kernel that has its headers:

```bash
cd packaging/arch
makepkg -si
```

### Debian and Ubuntu

Download `wrong8007-dkms` and `wrong8007-utils` from the [latest release](https://github.com/0x48piraj/wrong8007/releases/latest), then install them with the headers of your running kernel:

```bash
sudo apt install linux-headers-$(uname -r) ./wrong8007-dkms_*_all.deb ./wrong8007-utils_*.deb
```

DKMS builds the module now and again for every kernel you install later. The packages work on Debian 12 and Ubuntu 22.04 or newer.

### NixOS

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

### Install with DKMS

DKMS rebuilds the module whenever you install a new kernel.

Install `dkms` then run:

```bash
make dkms-install
```

This installs the source under `/usr/src/wrong8007-<version>` and places `wrong8007-params` and `wrong8007.service` under `/usr/local`.

**Build profiles:** DKMS builds every trigger by default. To select your own, copy a build profile to `/etc/wrong8007/build.config` (`.config` works too).

DKMS picks it up on the next build. Run `make dkms-install` again to rebuild right away.

**Check parameters:**

```bash
sudo wrong8007-params check
```

**Load now and on boot:**

```bash
sudo systemctl enable --now wrong8007
```

The service validates the parameters then loads the module with:

```bash
modprobe -C /etc/wrong8007/wrong8007.conf wrong8007
```

Order the service after the network when you use the [heartbeat](docs/triggers/network.md#heartbeat). Run `sudo systemctl edit wrong8007` and add:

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
> **Secure Boot:** Debian, Ubuntu and Fedora load the module only after you enroll the DKMS signing key once. [Secure Boot](docs/secure-boot.md) shows how.

### Uninstall

```bash
make dkms-uninstall
```

The parameter configuration is left in place.

### Unload and uninstall

Unload the module:

```bash
make remove
```

Remove the installed module:

```bash
make uninstall
```

### What happens on activation

The first trigger to fire runs the payload **once**. Later activations do nothing until the module is reloaded.

The kernel log shows whether the payload started. A payload that fails to start is retried with backoff for about a minute and a half (for example when the file is missing). While the system suspends or resumes the payload waits without using up those attempts. A payload that started is never run again and keeps running after the module is unloaded. Its exit status isn't collected.

> [!TIP]
> Wrap the payload while you test it to see its exit status in the journal:
>
> ```sh
> #!/bin/sh
> /usr/local/sbin/wipe
> logger -t wrong8007 "payload exited with status $?"
> ```
>
> Point `exec` back at the real payload once it works.

Trigger values such as the phrase and the payload string never appear in the kernel log.

## Triggers

Each trigger is compiled in through the build profile and armed by its load parameters.

| Trigger | Fires when | Armed by |
|---|---|---|
| [Keyboard](docs/triggers/keyboard.md) | A set phrase is typed | `phrase` |
| [USB](docs/triggers/usb.md) | A listed device is inserted or removed (any other device in whitelist mode) | `usb_devices`, `whitelist` |
| [Network](docs/triggers/network.md) | A matching IPv4 packet arrives or the heartbeat stops | `match_mac`, `match_ip`, `match_port`, `match_payload`, `heartbeat_*` |
| [Power](docs/triggers/power.md) | A power supply goes offline or comes online | `power_supply`, `power_event` |

Every trigger page lists its examples and its limits. Read the limits before you rely on a trigger.

## Contributing

New trigger implementations are welcome and encouraged.

Before contributing, please read:
- [Development guide](docs/development.md)
- [Security model](docs/security-model.md)

## Payload design

**Wrong Boot** defines *when* execution occurs, not *what* is executed.

For operators designing their wipe or sanitization payloads, see:

- [Data destruction & Wiping](docs/dd.md): Explores the common myths, historical standards, research and practical techniques for data sanitization.

### Who this project is for

- Security researchers
- Linux kernel developers
- High-risk environment operators
- Incident response and contingency planning

### Who this project is NOT for

- Stealth malware
- Unauthorized system access
- Persistent implants
- Remote command-and-control frameworks

If you'd like to shape its future:

- Star the repo to show support
- Open issues to discuss ideas or bugs
- Send PRs if you're building something cool (look into [development guide](docs/development.md))

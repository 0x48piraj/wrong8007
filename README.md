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

Load it (this checks the parameters first):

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

Order the service after the network when you use the [heartbeat](#heartbeat). Run `sudo systemctl edit wrong8007` and add:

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

## Keyboard-based trigger

The `wrong8007` module can trigger actions when a specific **phrase** is typed on the keyboard.

* **Case-sensitive** matching. `"nuke"` is different from `"NUKE"`.
* Matches **exactly** as typed, without ignoring spaces or punctuation.
* Phrases with a repeated beginning match too (`"aab"` typed as `"aaab"`).
* Phrases hold up to 128 bytes.

```
options wrong8007 exec=/usr/local/sbin/wipe phrase="correct horse battery"
```

#### Limitations

* Matches the characters the kernel's console keymap resolves keys to. X11 and Wayland layouts don't change them. Keep the console keymap on the layout you type with (`localectl set-keymap`).
* Each key must resolve to a single Latin-1 character. Special keys (Shift, Ctrl, arrows and F-keys) are ignored.
* Dead-key and Compose compositions are invisible to the keyboard notifier and cannot be matched.
* Requires the phrase to be typed **without mistakes**. A wrong key restarts the match.
* Does not capture keys from remote sessions.

> [!CAUTION]
> The phrase fires wherever you type it. That includes desktop applications, terminals and login prompts. Pick a phrase you never type by accident.

## USB-based triggers

USB triggers react to insertion, removal or both for one or more devices. A device is named by its **Vendor ID (VID)** and **Product ID (PID)**. `lsusb` and `./tools/wrong8007ctl usb-list` show them.

A rule reads `VID:PID[:EVENT]` and a list holds up to 16 rules separated by commas. VID and PID are 1 to 4 hex digits with an optional `0x`. EVENT is `insert`, `eject` or `any` in lowercase and defaults to `any`.

```
options wrong8007 usb_devices=1234:5678                     # insert or removal
options wrong8007 usb_devices=1234:5678:eject               # removal only
options wrong8007 usb_devices=1234:5678:insert,abcd:ef00:any
```

#### Device matching modes

* `whitelist=0` _(default)_: listed devices trigger execution and every other device is ignored.
* `whitelist=1`: listed devices are ignored and any other add or remove event triggers execution.

`CONFIG_WRONG8007_WHITELIST` sets the default at build time.

> [!CAUTION]
> Whitelist mode is intentionally broad. List every internal USB device (webcam, Bluetooth, fingerprint reader and hubs). Ordinary hotplug and resume from suspend can trigger execution otherwise.

> [!NOTE]
> An invalid rule stops the module from loading. Without rules the USB trigger stays disabled.

## Network-based triggers

The network trigger inspects incoming IPv4 packets. Every `match_` condition you set must hold for the same packet. The [heartbeat](#heartbeat) works on its own.

| Parameter | Matches |
|---|---|
| `match_mac=aa:bb:cc:dd:ee:ff` | Source MAC (12 hex digits or six pairs joined by `:` or `-`) |
| `match_ip=192.168.1.1` | Source IPv4 address |
| `match_port=1234` | TCP or UDP source or destination port |
| `match_payload=MAGIC` | String anywhere in the TCP or UDP payload (up to 512 bytes) |

#### Magic packet

A single UDP packet with a known payload acts as a remote kill switch:

```
options wrong8007 exec=/usr/local/sbin/wipe match_port=1234 match_payload=MAGIC
```

Build the companion tool:

```bash
make -C tools
```

Send the packet from another machine:

```bash
./tools/wrong8007ctl send <target-ip> 1234 MAGIC
```

#### Heartbeat

The trigger fires when no packet from `heartbeat_host` arrives within `heartbeat_timeout` seconds:

```
options wrong8007 exec=/usr/local/sbin/wipe heartbeat_host=192.168.1.1 heartbeat_interval=10 heartbeat_timeout=30
```

Any IPv4 packet from that host counts. Run this on the host to send heartbeats on purpose:

```bash
./tools/wrong8007ctl heartbeat <target-ip> 1234 -i 10
```

> [!NOTE]
> The timeout starts counting at load. The trigger fires when no heartbeat arrives within `heartbeat_timeout` seconds of loading (for example during boot). [Order the service after the network](#install-with-dkms) so the timeout starts once the network is up.

> [!NOTE]
> #### MAC and IP-only triggers
> A MAC-only or IP-only trigger fires on the first IPv4 packet from that device, routine traffic included. On a network where the device is already active that can happen right after load.
>
> They suit air-gapped or controlled environments, proximity-based activation and triggers that rely on a trusted device appearing. Prefer **payload-based triggers** when you want control over activation.

## Power-based trigger

The power trigger watches one power supply (usually the charger) and fires when it goes offline. Someone grabs the laptop, the cable pulls out and the payload runs.

`wrong8007ctl power-list` shows the supplies it can watch:

```bash
./tools/wrong8007ctl power-list
```

Name one with `power_supply`:

```
options wrong8007 power_supply=AC                         # charger unplugged
options wrong8007 power_supply=AC power_event=plug        # charger plugged in
```

* `power_event` is `unplug` _(default)_, `plug` or `any`.
* Only a change after load counts. A supply that is offline at load fires once it has been plugged in and unplugged again.
* The supply must exist at load and report an online state. Batteries are refused. At boot `wrong8007-params` waits up to 10 seconds for the adapter's driver to register it.
* A change while the machine sleeps counts once it resumes if the driver reports it. The ACPI adapter does.

> [!TIP]
> Load the module once the charger is in and stop it before you unplug the charger yourself (`sudo systemctl stop wrong8007`).

#### Limitations

* The trigger fires on the first offline reading. A worn plug or a bumped connector that drops the supply for a moment fires it too.
* A drop so short that the supply is back online before the trigger reads it goes unseen.
* A supply that disappears cannot be read. The trigger logs a warning and watches it again once it comes back under the same name.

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

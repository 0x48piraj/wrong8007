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
  <a href="docs/install.md">Installation</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/triggers/README.md">Triggers</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/security-model.md">Security model</a>
  &nbsp;&nbsp;&nbsp;•&nbsp;&nbsp;&nbsp;
  <a href="docs/manifesto.md">Philosophy</a>
</p>

* **Kernel-space monitoring**: Trigger conditions are evaluated directly by kernel subsystem hooks rather than by a userspace polling daemon.
* **Pluggable trigger framework**: Keyboard phrases, USB devices, network packets and power supplies. New triggers plug into the same core.
* **Operator-defined execution**: Run any script or binary, from data wipes to custom logic.
* **Fail-closed design**: Invalid configurations prevent module load rather than causing undefined behavior.

## Design

Wrong Boot separates trigger detection from execution. Triggers only report that a condition has been met; the core decides *whether* and *when* execution occurs. This separation keeps trigger implementations simple and execution behavior consistent.

Further design rationale is documented in the [design philosophy](docs/manifesto.md). The project's trust boundaries and security assumptions are described in the [security model](docs/security-model.md).

## Quick start

You need **root** on the machine and the headers for your running kernel. On Debian 12, Ubuntu 22.04 or newer download `wrong8007-dkms` and `wrong8007-utils` from the [latest release](https://github.com/0x48piraj/wrong8007/releases/latest), then install them:

```bash
sudo apt install linux-headers-$(uname -r) ./wrong8007-dkms_*_all.deb ./wrong8007-utils_*.deb
```

Copy the parameter template in place (readable by root only):

```bash
sudo install -m 0600 /usr/share/wrong8007/wrong8007.conf.example /etc/wrong8007/wrong8007.conf
```

Set `exec` to your payload and arm at least one [trigger](#triggers):

```bash
sudoedit /etc/wrong8007/wrong8007.conf
```

Check the parameters:

```bash
sudo wrong8007-params check
```

Load the module now and on boot:

```bash
sudo systemctl enable --now wrong8007
```

[Installation](docs/install.md) covers Arch Linux, NixOS, DKMS, source builds, build profiles and removal.

> [!IMPORTANT]
> Keep the parameters out of `/etc/modprobe.d`. Initramfs tools copy that directory into the boot image. The image is often readable by every user and `/boot` is usually left unencrypted.

> [!IMPORTANT]
> **Secure Boot:** Debian, Ubuntu and Fedora load the module only after you enroll the DKMS signing key once. [Secure Boot](docs/secure-boot.md) shows how.

## Triggers

Each trigger is compiled in through the build profile and armed by its load parameters.

| Trigger | Fires when | Armed by |
|---|---|---|
| [Keyboard](docs/triggers/keyboard.md) | A set phrase is typed | `phrase` |
| [USB](docs/triggers/usb.md) | A listed device is inserted or removed (any other device in whitelist mode) | `usb_devices`, `whitelist` |
| [Network](docs/triggers/network.md) | A matching IPv4 packet arrives or the heartbeat stops | `match_mac`, `match_ip`, `match_port`, `match_payload`, `heartbeat_*` |
| [Power](docs/triggers/power.md) | A power supply goes offline or comes online | `power_supply`, `power_event` |

Every trigger page lists its examples and its limits. Read the limits before you rely on a trigger.

## What happens on activation

The first trigger to fire runs the payload **once**. Later activations do nothing until the module is reloaded.

The kernel log shows whether the payload started. A payload that fails to start is retried with backoff for about a minute and a half (for example when the file is missing). While the system suspends or resumes the payload waits without using up those attempts. A payload that started is never run again and keeps running after the module is unloaded. Its exit status isn't collected.

> [!TIP]
> Wrap the payload while you test it to see its exit status in the journal:
>
> ```sh
> #!/bin/sh
> /usr/local/sbin/wrong8007-action
> logger -t wrong8007 "payload exited with status $?"
> ```
>
> Point `exec` back at the real payload once it works.

Trigger values such as the phrase and the payload string never appear in the kernel log.

## Payload design

**Wrong Boot** defines *when* execution occurs, not *what* is executed.

[`actions/poweroff-example.sh`](actions/poweroff-example.sh) is a good first payload. It powers the machine off without waiting for services and unsaved work is lost. Disk encryption protects the data once the power is off.

Install it from a copy of this repository:

```bash
sudo install -m 0755 actions/poweroff-example.sh /usr/local/sbin/wrong8007-action
```

For operators designing their wipe or sanitization payloads, see:

- [Data destruction & Wiping](docs/dd.md): Explores the common myths, historical standards, research and practical techniques for data sanitization.

## Who this project is for

- Security researchers
- Linux kernel developers
- High-risk environment operators
- Incident response and contingency planning

## Who this project is NOT for

- Stealth malware
- Unauthorized system access
- Persistent implants
- Remote command-and-control frameworks

## Contributing

New trigger implementations are welcome and encouraged.

Before contributing, please read:
- [Development guide](docs/development.md)
- [Security model](docs/security-model.md)

If you'd like to shape its future:

- Star the repo to show support
- Open issues to discuss ideas or bugs
- Send PRs if you're building something cool (look into [development guide](docs/development.md))

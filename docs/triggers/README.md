# Triggers

A trigger watches one kind of kernel event and reports a match to the core. The core runs the payload. Each trigger is compiled in through the build profile and armed by its load parameters in `/etc/wrong8007/wrong8007.conf`.

| Trigger | Fires when | Armed by |
|---|---|---|
| [Keyboard](keyboard.md) | A set phrase is typed | `phrase` |
| [USB](usb.md) | A listed device is inserted or removed (any other device in whitelist mode) | `usb_devices`, `whitelist` |
| [Network](network.md) | A matching IPv4 packet arrives or the heartbeat stops | `match_mac`, `match_ip`, `match_port`, `match_payload`, `heartbeat_*` |
| [Power](power.md) | A power supply goes offline or comes online | `power_supply`, `power_event` |

Arm as many triggers as you like. The first one to fire runs the payload once. `configs/wrong8007.conf.example` shows every option and [installation](../../README.md#usage) covers the build profile and the parameter file.

Every trigger page lists its limits. Read them before you rely on a trigger.

The [development guide](../development.md) shows how to build a new trigger.

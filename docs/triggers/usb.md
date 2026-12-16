# USB-based triggers

USB triggers react to insertion, removal or both for one or more devices. A device is named by its **Vendor ID (VID)** and **Product ID (PID)**. `lsusb` and `./tools/wrong8007ctl usb-list` show them.

A rule reads `VID:PID[:EVENT]` and a list holds up to 16 rules separated by commas. VID and PID are 1 to 4 hex digits with an optional `0x`. EVENT is `insert`, `eject` or `any` in lowercase and defaults to `any`.

```
options wrong8007 usb_devices=1234:5678                     # insert or removal
options wrong8007 usb_devices=1234:5678:eject               # removal only
options wrong8007 usb_devices=1234:5678:insert,abcd:ef00:any
```

## Device matching modes

* `whitelist=0` _(default)_: listed devices trigger execution and every other device is ignored.
* `whitelist=1`: listed devices are ignored and any other add or remove event triggers execution.

`CONFIG_WRONG8007_WHITELIST` sets the default at build time.

> [!CAUTION]
> Whitelist mode is intentionally broad. List every internal USB device (webcam, Bluetooth, fingerprint reader and hubs). Ordinary hotplug and resume from suspend can trigger execution otherwise.

> [!NOTE]
> An invalid rule stops the module from loading. Without rules the USB trigger stays disabled.

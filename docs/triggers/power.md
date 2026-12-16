# Power-based trigger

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

## Limitations

* The trigger fires on the first offline reading. A worn plug or a bumped connector that drops the supply for a moment fires it too.
* A drop so short that the supply is back online before the trigger reads it goes unseen.
* A supply that disappears cannot be read. The trigger logs a warning and watches it again once it comes back under the same name.

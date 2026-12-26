# Network-based triggers

The network trigger inspects incoming IPv4 packets. Every `match_` condition you set must hold for the same packet. The [heartbeat](#heartbeat) works on its own.

| Parameter | Matches |
|---|---|
| `match_mac=aa:bb:cc:dd:ee:ff` | Source MAC (12 hex digits or six pairs joined by `:` or `-`) |
| `match_ip=192.168.1.1` | Source IPv4 address |
| `match_port=1234` | TCP or UDP source or destination port |
| `match_payload=MAGIC` | String anywhere in the TCP or UDP payload (up to 512 bytes) |

## Magic packet

A single UDP packet with a known payload acts as a remote kill switch:

```
options wrong8007 exec=/usr/local/sbin/wrong8007-action match_port=1234 match_payload=MAGIC
```

Build the companion tool:

```bash
make -C tools
```

Send the packet from another machine:

```bash
./tools/wrong8007ctl send <target-ip> 1234 MAGIC
```

## Heartbeat

The trigger fires when no packet from `heartbeat_host` arrives within `heartbeat_timeout` seconds:

```
options wrong8007 exec=/usr/local/sbin/wrong8007-action heartbeat_host=192.168.1.1 heartbeat_interval=10 heartbeat_timeout=30
```

Any IPv4 packet from that host counts. Run this on the host to send heartbeats on purpose:

```bash
./tools/wrong8007ctl heartbeat <target-ip> 1234 -i 10
```

> [!NOTE]
> The timeout starts counting at load. The trigger fires when no heartbeat arrives within `heartbeat_timeout` seconds of loading (for example during boot). [Order the service after the network](../install.md#install-with-dkms) so the timeout starts once the network is up.

> [!NOTE]
> #### MAC and IP-only triggers
> A MAC-only or IP-only trigger fires on the first IPv4 packet from that device, routine traffic included. On a network where the device is already active that can happen right after load.
>
> They suit air-gapped or controlled environments, proximity-based activation and triggers that rely on a trusted device appearing. Prefer **payload-based triggers** when you want control over activation.

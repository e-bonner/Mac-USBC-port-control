This is a small program that can reset the built-in Thunderbolt/USB-C ports on Apple Silicon Macs. It is not designed to support the non-Thunderbolt ports on desktop Apple Silicon Macs, which use an external controller chip rather than being driven by the SoC. It is also not intended to control ports on docks or hubs.

This program cannot fully cut power output from the ports, but will disable the port such that MacOS does not see a connected device, then re-enables it.

This program has currently only been tested on an M1 Pro MacBook Pro running MacOS Sequoia.

> [!NOTE]  
> See also: [uhubctl](https://github.com/mvp/uhubctl), which can control power on the non-Thunderbolt built in ports on many Macs and on some hubs.
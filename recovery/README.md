# Recovery USB for the tested CFW setup

The supplied `boot_plugins.txt` is intentionally zero bytes. Copy it to the
root of a FAT32 USB drive and keep the drive available when testing plugins.
This bypass recovered the Evilnat 4.93 CEX console used for Native v2.

If a later build hangs on black, use the recovery USB to reach a working
system. Then back up the internal boot list and remove only the ds45pad entry,
retaining webMAN/FTP and unrelated required plugins. Do not copy the empty
file over the internal boot list unless you deliberately want an empty list.

The USB bypass does not prove a hardware fault, uninstall a plugin, or load
skipped plugins when the USB is unplugged. A successful boot without ds45pad
is a recovery result, not a controller-plugin test. Other firmware/HEN
recovery behavior is not validated by this project.

See the main README and `docs/INSTALAR_CFW.md` for current installation.

# PS3HEN compatibility status

**Native v2 is not validated on PS3HEN.** The working release was tested on
Evilnat 4.93 CEX with Cobra. An inherited SPRX format or a matching firmware
version number does not establish that the kernel payloads are compatible
with HEN or another kernel/service layout.

Do not follow the older game-plugin, port-7 or button-combination instructions
for this release. The native architecture uses the VSH plugin plus two LV2
payloads; `ds45pad_game.sprx` is not its primary implementation.

The [CFW guide](INSTALAR_CFW.md) documents the tested installation only. A
future HEN port needs its own kernel-address verification, loader compatibility
checks, recovery procedure and console testing before a supported installation
guide can be written. Current signature checks should not be described as a
universal compatibility check.

Use [release notes](RELEASE_V2.md) for the actual support boundary and
[architecture](ARQUITETURA.md) for the current design. The legacy sources are
retained for development; their presence is not a HEN support claim.

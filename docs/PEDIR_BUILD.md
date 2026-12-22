# Handoff for a future plugin build

Native v2 already includes the working SPRX and both payloads. The payloads
build locally; there is no need to request an external build for installation.
See [BUILD.md](BUILD.md).

If a future source change requires a new VSH plugin, prepare a local handoff
with the exact source changes, expected loader/context layout, target Evilnat
4.93 CEX setup, and current hashes from [RELEASE_V2.md](RELEASE_V2.md).
The recipient needs their own configured VSH PRX build environment and must
report compiler, module-format and packaging validation results.

Do not claim that generic PowerPC compilation is a VSH plugin build, or that
successful module packaging proves runtime behavior. Preserve the current
SPRX and record every binary change. The agent must not run proprietary SDK
executables.

The maintained fork is [mschiller890/DualSense-PS3](https://github.com/mschiller890/DualSense-PS3).
The owner authorized publishing this version there. Do not create upstream pull
requests. This build handoff does not authorize forum posts, messages to other
people, console uploads or publication to other repositories.

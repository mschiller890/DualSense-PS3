# PS3xPAD comparison — historical context

PS3xPAD was considered during earlier virtual-pad investigations. It is not
a dependency or installation step for Native v2. The current standard
DualSense setup uses the native driver, one controller on port 1 and the
physical PS button.

Do not follow the older port-7, button-combination or per-game plugin workflow
as part of this release. Do not load two controller plugins together to
validate native behavior: competing device ownership makes the result hard
to interpret.

Any future comparison must be a separate, controlled test with one controller
plugin enabled at a time, backed-up boot lists and a recovery path. Failure
of another plugin does not establish that this console or all plugins are
incompatible, and success does not prove that the two implementations have
the same behavior.

Use [CFW installation](INSTALAR_CFW.md) for the supported setup and
[release evidence](RELEASE_V2.md) for the actual results.

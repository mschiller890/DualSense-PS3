# Documentation — Native v2

Current release: 2026-12-22, tested on Evilnat 4.93 CEX with a standard
DualSense. All documents below describe this release unless explicitly marked
as investigation history. Portuguese filenames are retained for existing links;
their current contents are English.

| Document | Purpose |
|---|---|
| [Project README](../README.md) | Features, support scope, installation |
| [Release v2](RELEASE_V2.md) | Fixes, binary identity, runtime evidence |
| [CFW installation](INSTALAR_CFW.md) | Supported deployment and recovery |
| [HEN status](INSTALAR_HEN.md) | Explicitly unvalidated platform |
| [Diagnostics](DIAGNOSTICO.md) | Boot log, known symptoms, local dump reader |
| [Architecture](ARQUITETURA.md) | VSH loader and two kernel payloads |
| [Build](BUILD.md) | Reproducible payload build and required checks |
| [Host checks](../tests/README.md) | Test runners and their limits |
| [Maintenance tools](../tools/README.md) | Firmware and local dump utilities |
| [Recovery USB](../recovery/README.md) | Empty boot-list bypass on the tested console |
| [Build quick reference](COMPILAR.md) | Short command list |
| [Build handoff](PEDIR_BUILD.md) | Requirements for a separate plugin build |
| [Maintenance handoff](HANDOFF_RECONNECT.md) | Current state and constraints |
| [Reconnect findings](RECONNECT_493_FOLLOWUP.md) | Corrected firmware findings |
| [Console log review](CONSOLE_LOG_REVIEW.md) | Before/after startup evidence |
| [Roadmap](ROADMAP.md) | Completed work and remaining validation |
| [Stick behavior](ANALOGICOS.md) | Native behavior versus legacy calibration |
| [Research notes](PESQUISA.md) | Retained findings and discarded approaches |
| [PS3xPAD comparison](TESTE_PS3XPAD.md) | Historical comparison, not installation |
| [Deployment README](../ps3_ready/README.md) | Package contents and copy procedure |

Pre-rewrite documentation is preserved locally under
`build/docs-before-native-v2/`. Its old addresses, hypotheses, support claims,
and installation steps are not current instructions. The static disassembly
capture [RECONNECT_493_EVIDENCE.txt](RECONNECT_493_EVIDENCE.txt) is research
evidence, not a controller runtime log or current release manifest.

- [Paired-address persistence hardening — source only](PAIRED_STORE_HARDENING.md)

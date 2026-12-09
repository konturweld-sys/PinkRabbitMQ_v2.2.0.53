# PinkRabbitMQ source import

This repository contains the original binary package for PinkRabbitMQ v2.2.0.53 and a source snapshot imported from the upstream BITERP release.

## Provenance

- Upstream: https://github.com/BITERP/PinkRabbitMQ
- Upstream release: https://github.com/BITERP/PinkRabbitMQ/releases/tag/prmq_53
- Upstream tag: `prmq_53`
- Upstream commit: `44581f36257ac5d6cc9f23410e92b6ee932252a6`
- Upstream release date: 2026-01-20
- Upstream license: MIT (see `upstream/PinkRabbitMQ-v2.2.0.53/LICENSE`)

The imported snapshot is stored under `upstream/PinkRabbitMQ-v2.2.0.53/` so that the existing binary package and manifest in this repository remain unchanged. Original copyright notices and third-party license files are retained.

## Imported files

- First-party C++ implementation files under `src/`
- 1C Native API headers under `src/addin/`
- Vendored AMQP-CPP headers under `src/amqpcpp/`
- Vendored JSON and date headers used by the implementation
- Windows Visual Studio solution, projects, filters, module definition and MSBuild script under `windows/`
- Windows-specific connection adapter source files
- Linux CMake/build entry points
- Upstream test sources and test configuration template
- Upstream MIT and third-party license texts

## Dependency/build limitation

This is a source-code import, not yet a verified reproducible build. The upstream release also carries large prebuilt dependency libraries and additional vendored platform headers. Those binary libraries and the bulk of the POCO/OpenSSL/Linux platform header trees were not copied in this import.

In particular, the upstream Windows project references `lib/win_Win32`, `lib/win_x64` and `src/windows/` for POCO headers. Restore the matching dependency payload from the same upstream tag before attempting a clean Windows build. Do not substitute arbitrary versions of POCO, OpenSSL or AMQP-CPP.

No C++ behavior has been modified in this import. Publisher Confirms, mandatory publishing and Basic.Return handling remain future implementation work and must be added, compiled and tested before the component can be treated as providing confirmed delivery.

## Integrity/reference

The source snapshot was fetched from the immutable upstream tag `prmq_53`, not from the moving `master` branch. This keeps the imported source aligned with the v2.2.0.53 release used as the baseline.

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

## Dependency restoration

The 1C Native Add-in project uses the following Windows x64 dependency payload from the same upstream tag:

- POCO headers under `src/windows/Poco`
- OpenSSL 3.3.0 headers under `src/windows/openssl`
- 18 static/import libraries under `lib/win_x64` (AMQP-CPP, OpenSSL and POCO)

These files are restored on demand by:

```powershell
./scripts/Restore-PinkRabbitMQ-prmq_53-Dependencies.ps1
```

The script uses sparse Git checkout and refuses to continue unless the checked-out upstream tag resolves to commit `44581f36257ac5d6cc9f23410e92b6ee932252a6`. The large dependency binaries are not duplicated in this repository; they are retrieved from that immutable upstream commit. The restored dependency folders are ignored by Git.

## Windows x64 build verification

A Windows Server 2022 / MSVC v143 / Release x64 build has completed successfully:

- Workflow: https://github.com/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions/runs/48491158431
- Result: success; dependency restoration, compile, link and artifact upload all passed
- Compiler errors: 0
- Compiler warnings: 56 (mostly existing non-copyable exception throws; also integer narrowing and a POCO incomplete-type warning)
- Built DLL SHA-256: `0CE981CF4C4E3D2421AF75DA90446AC65508785314097F2BC74C118A332508D9`
- Build artifact: https://github.com/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions/runs/48491158431/artifacts/16375356024

This verifies the unmodified upstream v2.2.0.53 baseline can compile and link for Windows x64 using the pinned dependencies. It does not yet validate runtime behavior against RabbitMQ.

No C++ behavior has been modified in this import. Publisher Confirms, mandatory publishing and Basic.Return handling remain future implementation work and must be added, compiled and tested before the component can be treated as providing confirmed delivery.

## Integrity/reference

The source snapshot was fetched from the immutable upstream tag `prmq_53`, not from the moving `master` branch. This keeps the imported source aligned with the v2.2.0.53 release used as the baseline.

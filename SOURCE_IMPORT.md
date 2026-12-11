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

The modified component has been built successfully on Windows Server 2022 with MSVC v143, Release, x64, retaining the upstream component version string `2.2.0.53`.

- Workflow: https://github.com/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions/runs/48826444799
- Result: dependency restoration, compilation, linking and artifact upload all passed
- Compiler errors: 0
- Compiler warnings: 57 (predominantly upstream non-copyable exception warnings, plus existing narrowing/incomplete-type warnings)
- Built DLL SHA-256: `BA5CF3AF07CD7788047EAFB7F52233079481D71F9A108ECE426EB35E9662C69C`
- Build artifact: https://api.github.com/repos/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions/artifacts/16545241071/zip

## RabbitMQ integration verification

The shared C++ publisher path and Native API were built and exercised against RabbitMQ **4.3.2**:

- 32 tests passed; 2 TLS tests skipped because TLS test certificates/configuration were not supplied
- Publisher ACK for a routed message
- Publisher NACK using a queue configured with `x-overflow=reject-publish`
- Basic.Return for mandatory unroutable publication (`312 / NO_ROUTE`)
- ACK with `mandatory=false` for an unroutable publication, with routing correctly reported as unknown
- Confirmed publishing while a consumer is already active on the same read channel
- Legacy transactional `BasicPublish` still works after a confirmed publication
- Native API optional-parameter defaults and component version `2.2.0.53`

The Windows x64 adapter was compiled and linked. Runtime integration tests were executed on the Linux adapter using the same shared C++ publishing implementation and the exact upstream AMQP-CPP dependency baseline. The Windows DLL has not yet been installed into the user's 1C environments.

## Publisher confirms implementation

The new Native API method `BasicPublishConfirmed` exposes Publisher ACK/NACK, mandatory routing and Basic.Return. Its return contract and retry semantics are documented in [PUBLISHER_CONFIRMS.md](PUBLISHER_CONFIRMS.md).

The original `BasicPublish` method remains available and unchanged. The confirmed path uses the read/consumer channel, separate from the legacy transactional publisher channel.

`BasicPublishConfirmed` is registered under both `BasicPublishConfirmed` and `БазоваяПубликацияСПодтверждением`. The fourth argument is validated as `flags=0`; routing is controlled by the separate `mandatory` argument. `persistent=false` explicitly sets AMQP delivery mode 1.
## Integrity/reference

The source snapshot was fetched from the immutable upstream tag `prmq_53`, not from the moving `master` branch. This keeps the imported source aligned with the v2.2.0.53 release used as the baseline.

## Current Gate 1 build (2026-12-11)

- Source commit: `4981c1239ecc4bf0125161161155a0c65987ae39`
- Windows x64 Release build: successful; MSVC v143.
- DLL SHA-256: `BA5CF3AF07CD7788047EAFB7F52233079481D71F9A108ECE426EB35E9662C69C`
- GitHub Actions artifact: `16545241071` (ZIP digest `b10c290b8c90bb9de28b0cf2ea63a58ca690f58c2acf8127ff823252ee376403`).
- RabbitMQ 4.3.2 integration suite: 32 passed, 2 TLS tests skipped, 0 failed.
- The Russian alias is compiled and registered in the Native API. The Python test binding used by CI does not support invoking non-ASCII method names, so this alias still requires a direct 1C runtime check.
- The Windows DLL has been compiled but has not been installed or runtime-tested in the user's 1C environments.

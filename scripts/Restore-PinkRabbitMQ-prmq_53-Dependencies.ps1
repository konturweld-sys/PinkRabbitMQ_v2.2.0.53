[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"

$ExpectedCommit = "44581f36257ac5d6cc9f23410e92b6ee932252a6"
$Tag = "prmq_53"
$UpstreamUrl = "https://github.com/BITERP/PinkRabbitMQ.git"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$SourceRoot = Join-Path $RepoRoot "upstream/PinkRabbitMQ-v2.2.0.53"
$TempRoot = Join-Path $env:TEMP ("PinkRabbitMQ-prmq_53-" + [guid]::NewGuid().ToString("N"))

if (-not (Test-Path (Join-Path $SourceRoot "windows/WindowsAddin/WindowsAddin.vcxproj"))) {
    throw "Imported PinkRabbitMQ v2.2.0.53 Visual Studio project was not found: $SourceRoot"
}

try {
    Write-Host "Cloning upstream $Tag ($ExpectedCommit) with sparse checkout..."
    & git clone --filter=blob:none --no-checkout --depth 1 --branch $Tag $UpstreamUrl $TempRoot
    if ($LASTEXITCODE -ne 0) { throw "git clone failed with exit code $LASTEXITCODE" }

    $ActualCommit = (& git -C $TempRoot rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw "Unable to resolve upstream HEAD" }
    if ($ActualCommit -ne $ExpectedCommit) {
        throw "Upstream tag mismatch. Expected $ExpectedCommit, got $ActualCommit"
    }

    & git -C $TempRoot sparse-checkout init --cone
    if ($LASTEXITCODE -ne 0) { throw "git sparse-checkout init failed" }

    & git -C $TempRoot sparse-checkout set src/windows/Poco src/windows/openssl lib/win_x64
    if ($LASTEXITCODE -ne 0) { throw "git sparse-checkout set failed" }

    & git -C $TempRoot checkout $Tag
    if ($LASTEXITCODE -ne 0) { throw "git checkout $Tag failed" }

    $DependencyTargets = @(
        @{ Source = (Join-Path $TempRoot "src/windows/Poco"); Destination = (Join-Path $SourceRoot "src/windows/Poco") },
        @{ Source = (Join-Path $TempRoot "src/windows/openssl"); Destination = (Join-Path $SourceRoot "src/windows/openssl") },
        @{ Source = (Join-Path $TempRoot "lib/win_x64"); Destination = (Join-Path $SourceRoot "lib/win_x64") }
    )

    foreach ($Dependency in $DependencyTargets) {
        if (-not (Test-Path $Dependency.Source)) {
            throw "Dependency directory missing in upstream tag: $($Dependency.Source)"
        }
        $Parent = Split-Path $Dependency.Destination -Parent
        New-Item -ItemType Directory -Force -Path $Parent | Out-Null
        if (Test-Path $Dependency.Destination) {
            Remove-Item -LiteralPath $Dependency.Destination -Recurse -Force
        }
        Copy-Item -LiteralPath $Dependency.Source -Destination $Dependency.Destination -Recurse -Force
        Write-Host "Restored: $($Dependency.Destination)"
    }

    $Libraries = Get-ChildItem (Join-Path $SourceRoot "lib/win_x64") -Filter "*.lib" -File
    if ($Libraries.Count -ne 18) {
        throw "Expected 18 x64 import/static libraries from $Tag, found $($Libraries.Count)"
    }

    Write-Host "Restored $($Libraries.Count) x64 libraries from immutable upstream commit $ActualCommit"
    $Libraries | Get-FileHash -Algorithm SHA256 | Format-Table -AutoSize
}
finally {
    if (Test-Path $TempRoot) {
        Remove-Item -LiteralPath $TempRoot -Recurse -Force
    }
}

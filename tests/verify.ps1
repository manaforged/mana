$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$env:MANA_HOME = $root
$out = Join-Path $root ".mana\verify"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$bootstrap = Join-Path $root ".mana\build\mana.exe"
if (-not (Test-Path $bootstrap)) {
    Write-Output "no bootstrap compiler: put a released or cross-built mana.exe at .mana\build\mana.exe"
    exit 1
}
$stage2 = Join-Path $out "stage2.exe"
$stage3 = Join-Path $out "stage3.exe"

function Invoke-Mana {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "failed: $Program $($Arguments -join ' ')"
    }
}

function Invoke-Captured {
    param([string]$Program, [string[]]$Arguments, [string]$Output)
    $options = @{ FilePath = $Program; RedirectStandardOutput = $Output; NoNewWindow = $true }
    if ($Arguments.Count -gt 0) {
        $options.ArgumentList = $Arguments
    }
    $process = Start-Process @options -Wait -PassThru
    if ($process.ExitCode -ne 0) {
        throw "failed: $Program"
    }
}

function Test-Same {
    param([string]$Expected, [string]$Actual)
    if ((Get-FileHash $Expected).Hash -ne (Get-FileHash $Actual).Hash) {
        throw "differ: $Expected $Actual"
    }
}

Invoke-Mana $bootstrap @("build", "mana.mana", "-o", $stage2)
Invoke-Mana $stage2 @("build", "mana.mana", "-o", $stage3)
Test-Same $stage2 $stage3
Write-Output "native stage fixpoint match"

$dist = Join-Path $out "dist"
if (Test-Path $dist) {
    Remove-Item -Recurse -Force $dist
}
New-Item -ItemType Directory -Force -Path (Join-Path $dist "archive") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $dist "elsewhere") | Out-Null
Copy-Item $stage2 (Join-Path $dist "archive\mana.exe")
Copy-Item -Recurse (Join-Path $root "std") (Join-Path $dist "archive\std")
Copy-Item (Join-Path $root "examples\hello.mana") (Join-Path $dist "elsewhere\hello.mana")
$savedPath = $env:PATH
$savedHome = $env:MANA_HOME
Push-Location (Join-Path $dist "elsewhere")
$env:PATH = "C:\nonexistent"
Remove-Item Env:MANA_HOME
Invoke-Captured (Join-Path $dist "archive\mana.exe") @("run", "hello.mana") (Join-Path $dist "hello.txt")
$env:PATH = $savedPath
$env:MANA_HOME = $savedHome
Pop-Location
Test-Same (Join-Path $root "examples\hello.out") (Join-Path $dist "hello.txt")
Write-Output "pass: unpacked archive runs with an empty PATH"

foreach ($example in Get-ChildItem (Join-Path $root "examples\*.mana")) {
    $name = $example.BaseName
    $program = Join-Path $out "$name.exe"
    Invoke-Mana $stage2 @("build", $example.FullName, "-o", $program)
    $expected = Join-Path $root "examples\$name.out"
    if (Test-Path $expected) {
        $actual = Join-Path $out "$name.example.out"
        $data = Join-Path $root "examples\data\$name.txt"
        if (Test-Path $data) {
            Invoke-Captured $program @("examples/data/$name.txt") $actual
        } else {
            Invoke-Captured $program @() $actual
        }
        Test-Same $expected $actual
    }
    Write-Output "pass: examples/$name"
}

foreach ($bench in Get-ChildItem (Join-Path $root "bench\*.mana")) {
    Invoke-Mana $stage2 @("build", $bench.FullName, "-o", (Join-Path $out "bench-$($bench.BaseName).exe"))
    Write-Output "pass: bench/$($bench.BaseName)"
}

Invoke-Mana $stage2 @("doc", "--check", "-o", (Join-Path $out "doc"))
Write-Output "pass: std reference examples"

foreach ($manifest in Get-ChildItem (Join-Path $root "apps\*\mana.toml")) {
    Push-Location $manifest.DirectoryName
    Invoke-Mana $stage2 @("check")
    Pop-Location
    Write-Output "pass: apps/$($manifest.Directory.Name)"
}

Invoke-Mana $stage2 @("test", "--repeat")
Invoke-Mana $stage2 @("test", "--self")
Write-Output "verification passed"

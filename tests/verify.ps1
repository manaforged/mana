$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$env:MANA_HOME = $root
$out = Join-Path $root ".mana\verify"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$bootstrap = Join-Path $root ".mana\build\mana.exe"
if (-not (Test-Path $bootstrap)) {
    $hint = "put a released or cross-built mana.exe at .mana\build\mana.exe"
    Write-Output "no bootstrap compiler: $hint"
    exit 1
}
$stage2Dir = Join-Path $out "stage2"
$stage3Dir = Join-Path $out "stage3"
New-Item -ItemType Directory -Force -Path $stage2Dir, $stage3Dir | Out-Null
$stage2 = Join-Path $stage2Dir "mana.exe"
$stage3 = Join-Path $stage3Dir "mana.exe"

function Invoke-Mana {
    param([string]$Program, [string[]]$Arguments)
    $ErrorActionPreference = "Continue"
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
Test-Same (Join-Path $stage2Dir "mana.pdb") (Join-Path $stage3Dir "mana.pdb")
Write-Output "native stage fixpoint match"

$sources = @("compiler", "std", "apps", "examples", "bench") |
    ForEach-Object { Get-ChildItem (Join-Path $root $_) -Recurse -File -Filter "*.mana" } |
    Where-Object { $_.FullName -notmatch '[\\/]\.mana[\\/]' } |
    Sort-Object FullName
$format = @("fmt", "--check", "mana.mana") + @($sources.FullName)
Invoke-Mana $stage2 $format
Write-Output "formatting matches mana fmt"

$stdImports = New-Object System.Collections.Generic.List[string]
$stdRoot = Join-Path $root "std"
foreach ($source in Get-ChildItem $stdRoot -Recurse -File -Filter "*.mana" |
    Sort-Object FullName) {
    $relative = $source.FullName.Substring($stdRoot.Length + 1).Replace("\", "/")
    if ($relative -match '^os/[^/]+/' -or $relative -eq "prelude.mana") { continue }
    if (Test-Path ((Split-Path -Parent $source.FullName) + ".mana")) { continue }
    $module = $relative.Substring(0, $relative.Length - 5).Replace("/", ".")
    $alias = "std_" + $module.Replace(".", "_")
    $stdImports.Add("import $module as $alias;")
}
$stdImports.Add("fn main() {}")
$stdAll = Join-Path $out "std_all.mana"
[IO.File]::WriteAllText($stdAll, ($stdImports -join "`n") + "`n")
foreach ($target in @("linux", "macos", "windows")) {
    Invoke-Mana $stage2 @("check", "--target", $target, $stdAll)
}
Write-Output "pass: std modules"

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
$archived = Join-Path $dist "archive\mana.exe"
Invoke-Captured $archived @("run", "hello.mana") (Join-Path $dist "hello.txt")
$env:PATH = $savedPath
$env:MANA_HOME = $savedHome
Pop-Location
Test-Same (Join-Path $root "examples\hello.out") (Join-Path $dist "hello.txt")
Write-Output "pass: unpacked archive runs with an empty PATH"

foreach ($example in Get-ChildItem (Join-Path $root "examples\*.mana") -File) {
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

foreach ($bench in Get-ChildItem (Join-Path $root "bench\*.mana") -File) {
    $benchOut = Join-Path $out "bench-$($bench.BaseName).exe"
    Invoke-Mana $stage2 @("build", $bench.FullName, "-o", $benchOut)
    Write-Output "pass: bench/$($bench.BaseName)"
}

Invoke-Mana $stage2 @("doc", "--check", "-o", (Join-Path $out "doc"))
Write-Output "pass: std reference examples"
$guide = Join-Path $out "guide"
if (Test-Path $guide) { Remove-Item -Recurse -Force $guide }
New-Item -ItemType Directory -Force -Path $guide | Out-Null
$count = 0
foreach ($page in Get-ChildItem (Join-Path $root "docs\guide\*.md") -File) {
    $block = $null
    foreach ($line in Get-Content $page.FullName) {
        if ($null -eq $block -and $line -eq '```mana') {
            $block = New-Object System.Collections.Generic.List[string]
        } elseif ($null -ne $block -and $line -eq '```') {
            $count += 1
            $file = Join-Path $guide "$($page.BaseName)-$count.mana"
            [IO.File]::WriteAllText($file, ($block -join "`n") + "`n")
            Invoke-Mana $stage2 @("check", $file)
            $block = $null
        } elseif ($null -ne $block) {
            $block.Add($line)
        }
    }
}
Write-Output "pass: guide programs"

foreach ($manifest in Get-ChildItem (Join-Path $root "apps\*\mana.toml") -File) {
    Push-Location $manifest.DirectoryName
    $deps = Join-Path $manifest.DirectoryName ".mana\deps"
    if (Test-Path $deps) { Remove-Item -Recurse -Force $deps }
    Invoke-Mana $stage2 @("check")
    Invoke-Mana $stage2 @("test")
    Pop-Location
    Write-Output "pass: apps/$($manifest.Directory.Name)"
}

$pkg = Join-Path $out "packages"
if (Test-Path $pkg) { Remove-Item -Recurse -Force $pkg }
$lib = Join-Path $pkg "lib"
$app = Join-Path $pkg "app"
New-Item -ItemType Directory -Force -Path (Join-Path $lib "src"), (Join-Path $app "src") | Out-Null
function Write-Text {
    param([string]$Path, [string]$Text)
    [IO.File]::WriteAllText($Path, $Text.Replace("\n", "`n"))
}
function Invoke-Git {
    param([string[]]$Arguments)
    $ErrorActionPreference = "Continue"
    & git -C $lib -c user.email=verify@localhost -c user.name=verify `
        -c core.autocrlf=false @Arguments 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "failed: git $($Arguments -join ' ')" }
}
$manifest = '[package]\nname = "NAME"\nversion = "0.1.0"\nentry = "src/ENTRY.mana"\n'
Write-Text (Join-Path $lib "mana.toml") $manifest.Replace("NAME", "greet").Replace("ENTRY", "greet")
Write-Text (Join-Path $lib "src\greet.mana") 'pub fn hello() -> str {\n    return "first";\n}\n'
Invoke-Git @("init", "-q")
Invoke-Git @("add", "-A")
Invoke-Git @("commit", "-qm", "first")
Write-Text (Join-Path $app "mana.toml") $manifest.Replace("NAME", "app").Replace("ENTRY", "main")
$main = 'import greet;\n\nfn main() {\n    print(greet.hello());\n}\n'
Write-Text (Join-Path $app "src\main.mana") $main
Push-Location $app
Invoke-Mana $stage2 @("add", $lib, "--name", "greet")
Write-Text (Join-Path $lib "src\greet.mana") 'pub fn hello() -> str {\n    return "second";\n}\n'
Invoke-Git @("commit", "-qam", "second")
Remove-Item -Recurse -Force (Join-Path $app ".mana\deps")
$pinned = (& $stage2 run | Out-String).Trim()
Pop-Location
if ($pinned -ne "first") {
    throw "mana.lock did not pin the first commit, got '$pinned'"
}
Write-Output "pass: git dependencies resolve through mana.lock"

$proj = Join-Path $out "project"
if (Test-Path $proj) { Remove-Item -Recurse -Force $proj }
New-Item -ItemType Directory -Force -Path $proj | Out-Null
Push-Location $proj
Invoke-Mana $stage2 @("init", "shapes", "--lib")
Pop-Location
$shapes = Join-Path $proj "shapes"
$square = 'pub const SIDES: int = 4;\n\npub fn area(side: int) -> int {\n' +
    '    return side * SIDES;\n}\n'
Write-Text (Join-Path $shapes "src\square.mana") $square
$area = 'import fs;\nimport square;\n\n@effects(fs)\nfn main() {\n' +
    '    print(square.area(square.SIDES));\n' +
    '    print(fs.is_file("mana.toml"));\n}\n'
Push-Location $shapes
Invoke-Mana $stage2 @("check")
Invoke-Mana $stage2 @("check", (Join-Path $shapes "src\square.mana"))
$ErrorActionPreference = "Continue"
& $stage2 build 2>$null | Out-Null
$built = $LASTEXITCODE
$ErrorActionPreference = "Stop"
if ($built -eq 0) { throw "a library built as a program" }
Write-Text (Join-Path $shapes "tests\accept\area.mana") $area
Pop-Location
Push-Location (Join-Path $shapes "src")
$orphan = (& $stage2 test | Out-String)
if ($LASTEXITCODE -eq 0 -or $orphan -notmatch "area.mana: no .expect file") {
    throw "a case with no .expect was not reported"
}
& $stage2 test --bless | Out-Null
Invoke-Mana $stage2 @("test")
Pop-Location
$blessed = Get-Content (Join-Path $shapes "tests\accept\area.expect")
if (-not ($blessed -contains "16") -or -not ($blessed -contains "true")) {
    throw "the blessed case did not run from the project root"
}
Write-Output "pass: library projects, new cases, and the case working directory"

Invoke-Mana $stage2 @("test", "--self")
Invoke-Mana $stage2 @("test", "--repeat")
Write-Output "verification passed"

param([ValidateSet('COMBATFS', 'SIM1', 'MAIN', 'FE', 'NUMERIC', 'FLIGHT', 'UTIL', 'BOOSTER', 'CHAIN', 'BF109E', 'FW190A', 'P47D', 'P51D')][string]$Target)

$ErrorActionPreference = 'Stop'
$reccmp = Join-Path $PSScriptRoot '.venv/Scripts'
$build = Join-Path $PSScriptRoot 'build'
$reports = Join-Path $build 'reports'
$original = Join-Path $PSScriptRoot 'original/Combat Flight Simulator'

$targets = [ordered]@{ COMBATFS = 'COMBATFS.EXE'; SIM1 = 'SIM1.sim'; MAIN = 'MAIN.DLL'; FE = 'FE.DLL'; NUMERIC = 'NUMERIC.DLL'; FLIGHT = 'FLIGHT.DLL'; UTIL = 'UTIL.DLL'; BOOSTER = 'BOOSTER.DLL'; CHAIN = 'CHAIN.DLL'; BF109E = 'BF109e.gau'; FW190A = 'FW190a.gau'; P47D = 'P47d.gau'; P51D = 'P51d.gau' }
$selected = if ($Target) { $Target.ToUpperInvariant() } else { $targets.Keys }
foreach ($name in $selected) {
    foreach ($file in $targets[$name], "$name.pdb") {
        if (!(Test-Path -LiteralPath (Join-Path $build "$name/$file") -PathType Leaf)) {
            throw "Missing $file. Run build.cmd first."
        }
    }
}

# reccmp reads annotations from C and C++ only.
foreach ($name in 'FE', 'NUMERIC', 'UTIL') {
    if (!(Test-Path -LiteralPath (Join-Path $build $name) -PathType Container)) { continue }
    & "$reccmp/python.exe" (Join-Path $PSScriptRoot 'scripts/comparison/assembler_symbols.py') $name (Join-Path $PSScriptRoot "src/modules/$name") (Join-Path $build "$name/assembler.csv")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

& "$reccmp/reccmp-project.exe" -C $PSScriptRoot detect --what original --search-path $original (Join-Path $original 'sim') (Join-Path $original 'modules') (Join-Path $original 'gauges')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$paths = foreach ($name in $targets.Keys) {
    $path = Join-Path $build $name
    if (Test-Path -LiteralPath $path -PathType Container) { $path }
}
& "$reccmp/reccmp-project.exe" -C $build detect --what recompiled --search-path $paths
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

New-Item -ItemType Directory -Force -Path $reports | Out-Null
Push-Location $build
try {
    foreach ($name in $selected) {
        & "$reccmp/reccmp-reccmp.exe" --target $name --html "reports/$name.html" --json "reports/$name.json"
        $result = $LASTEXITCODE
        if ($result -ne 0) { break }
    }
} finally {
    Pop-Location
}
exit $result

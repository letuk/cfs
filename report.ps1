$ErrorActionPreference = 'Stop'
$reccmp = Join-Path $PSScriptRoot '.venv/Scripts'
$build = Join-Path $PSScriptRoot 'build'
$original = Join-Path $PSScriptRoot 'original/Combat Flight Simulator'

if (!(Test-Path -LiteralPath (Join-Path $build 'COMBATFS.EXE') -PathType Leaf) -or
    !(Test-Path -LiteralPath (Join-Path $build 'COMBATFS.pdb') -PathType Leaf)) {
    throw 'Build COMBATFS.EXE and COMBATFS.pdb with build.cmd first.'
}

& "$reccmp/reccmp-project.exe" -C $PSScriptRoot detect --what original --search-path $original
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& "$reccmp/reccmp-project.exe" -C $build detect --what recompiled --search-path $build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Push-Location $build
try {
    & "$reccmp/reccmp-reccmp.exe" --target COMBATFS --html COMBATFS.html --json COMBATFS.json
    $result = $LASTEXITCODE
} finally {
    Pop-Location
}
exit $result

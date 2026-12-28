$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$build = Join-Path $root 'build'
if (!(Test-Path -LiteralPath $build)) { return }
if ((Get-Item -LiteralPath $build -Force).Attributes.HasFlag([IO.FileAttributes]::ReparsePoint) -or
    (Get-ChildItem -LiteralPath $build -Force -Recurse -Attributes ReparsePoint)) {
    throw 'Refusing to clean a build tree containing links.'
}
foreach ($entry in Get-ChildItem -LiteralPath $build -Force) {
    if ((Resolve-Path -LiteralPath $entry.FullName).Path -ne (Join-Path $build $entry.Name)) {
        throw 'Unexpected build path.'
    }
    Remove-Item -LiteralPath $entry.FullName -Recurse -Force
}

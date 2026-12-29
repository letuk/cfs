# Compare all targets, or only the given ones, and write build/reports/index.html.
param([string[]]$Target = @())

& (Join-Path $PSScriptRoot '.venv/Scripts/python.exe') (Join-Path $PSScriptRoot 'scripts/comparison/report.py') @Target
exit $LASTEXITCODE

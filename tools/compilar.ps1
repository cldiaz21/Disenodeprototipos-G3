param([string]$ArduinoCli = "arduino-cli", [string]$ConfigFile = "")
$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$BuildOutput = Join-Path $ProjectRoot "build"
$SketchPath = Join-Path $ProjectRoot "firmware/ConsolaColorExperimental"
$CliArgs = @()
if ($ConfigFile) { $CliArgs += @("--config-file", $ConfigFile) }
$CliArgs += @("compile", "--fqbn", "rp2040:rp2040:waveshare_rp2350_plus:freq=150", "--build-property", "build.warn_data_percentage=75", "--output-dir", $BuildOutput, $SketchPath)
& $ArduinoCli @CliArgs
if ($LASTEXITCODE -ne 0) { throw "La compilacion fallo: $LASTEXITCODE" }
Write-Host "Compilacion terminada. Salida: $BuildOutput"

<#
.SYNOPSIS
    Script de automacao (setup, compilacao, upload e monitor serial) para a placa Guition JC4827W543 (ESP32-S3).

.DESCRIPTION
    O FQBN padrao utiliza FlashSize=4M por compatibilidade ampla.
    Em variantes JC4827W543 com 16 MB de Flash, voce pode sobrescrever com:
      -Fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=huge_app,CDCOnBoot=cdc"

.EXAMPLE
    .\scripts\build.ps1 -Action setup
    .\scripts\build.ps1 -Action compile
    .\scripts\build.ps1 -Action all -Port COM4
    .\scripts\build.ps1 -Action monitor -Port COM4
    .\scripts\build.ps1 -Action clean
#>

[CmdletBinding()]
param(
    [ValidateSet("setup", "compile", "upload", "monitor", "all", "clean")]
    [string]$Action = "compile",

    [string]$Port = "",

    [string]$Fqbn = "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=4M,PartitionScheme=huge_app,CDCOnBoot=cdc",

    [int]$Baud = 115200
)

$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent $PSScriptRoot
$SketchDir = Join-Path $RepoRoot "firmware\central_hub"
$BuildDir = Join-Path $RepoRoot "build"
$SecretsFile = Join-Path $SketchDir "secrets.h"
$SecretsExample = Join-Path $SketchDir "secrets.h.example"

$Esp32BoardUrl = "https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json"
$RequiredLibraries = @(
    "GFX Library for Arduino",
    "PicoMQTT",
    "ArduinoJson"
)

function Assert-ArduinoCli {
    $cli = Get-Command "arduino-cli" -ErrorAction SilentlyContinue
    if (-not $cli) {
        Write-Host ""
        Write-Host "[ERRO] 'arduino-cli' nao encontrado no PATH." -ForegroundColor Red
        Write-Host "Instale utilizando um dos comandos abaixo e reabra o terminal:" -ForegroundColor Yellow
        Write-Host "  winget install ArduinoSA.CLI"
        Write-Host "  ou baixe em: https://arduino.github.io/arduino-cli/latest/installation/"
        exit 1
    }
}

function Invoke-Cli {
    param([string[]]$Arguments)
    Write-Host ">> arduino-cli $($Arguments -join ' ')" -ForegroundColor Cyan
    & arduino-cli @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Falha ao executar: arduino-cli $($Arguments -join ' ')"
    }
}

function Assert-SecretsFile {
    if (-not (Test-Path $SecretsFile)) {
        Write-Host ""
        Write-Host "[ERRO] Arquivo de credenciais nao encontrado: $SecretsFile" -ForegroundColor Red
        Write-Host "Crie o arquivo a partir do exemplo e preencha suas credenciais Wi-Fi/MQTT:" -ForegroundColor Yellow
        Write-Host "  Copy-Item `"$SecretsExample`" `"$SecretsFile`""
        exit 1
    }
}

function Assert-Port {
    if ([string]::IsNullOrWhiteSpace($Port)) {
        Write-Host ""
        Write-Host "[ERRO] Informe a porta serial com -Port (ex.: -Port COM4)." -ForegroundColor Red
        Write-Host "Portas detectadas pelo arduino-cli:" -ForegroundColor Yellow
        & arduino-cli board list
        exit 1
    }
}

function Invoke-Setup {
    Assert-ArduinoCli
    Write-Host "=== Configurando ambiente Arduino SDK (ESP32-S3 + Bibliotecas) ===" -ForegroundColor Green

    Invoke-Cli @("core", "update-index", "--additional-urls", $Esp32BoardUrl)
    Invoke-Cli @("core", "install", "esp32:esp32", "--additional-urls", $Esp32BoardUrl)
    Invoke-Cli @("lib", "update-index")

    foreach ($lib in $RequiredLibraries) {
        Invoke-Cli @("lib", "install", $lib)
    }

    Write-Host "=== Setup concluido com sucesso! ===" -ForegroundColor Green
}

function Invoke-Compile {
    Assert-ArduinoCli
    Assert-SecretsFile

    if (-not (Test-Path $BuildDir)) {
        New-Item -ItemType Directory -Path $BuildDir | Out-Null
    }

    Write-Host "=== Compilando firmware para $Fqbn ===" -ForegroundColor Green
    Invoke-Cli @(
        "compile",
        "--fqbn", $Fqbn,
        "--warnings", "default",
        "--output-dir", $BuildDir,
        $SketchDir
    )
    Write-Host "=== Compilacao concluida! Artefatos em: $BuildDir ===" -ForegroundColor Green
}

function Invoke-Upload {
    Assert-ArduinoCli
    Assert-Port

    if (-not (Test-Path $BuildDir) -or -not (Get-ChildItem -Path $BuildDir -ErrorAction SilentlyContinue)) {
        Write-Host "[AVISO] Diretorio de build vazio; compilando antes do upload..." -ForegroundColor Yellow
        Invoke-Compile
    }

    Write-Host "=== Gravando firmware no JC4827W543 ($Port) ===" -ForegroundColor Green
    Write-Host "Dica ESP32-S3: se o USB CDC nativo nao reiniciar automaticamente, segure BOOT, aperte RST e solte BOOT." -ForegroundColor Yellow
    Invoke-Cli @(
        "upload",
        "-p", $Port,
        "--fqbn", $Fqbn,
        "--input-dir", $BuildDir,
        $SketchDir
    )
    Write-Host "=== Upload concluido com sucesso! ===" -ForegroundColor Green
}

function Invoke-Monitor {
    Assert-ArduinoCli
    Assert-Port

    Write-Host "=== Abrindo Monitor Serial ($Port @ $Baud bps) ===" -ForegroundColor Green
    Invoke-Cli @(
        "monitor",
        "-p", $Port,
        "--config", "baudrate=$Baud"
    )
}

function Invoke-Clean {
    if (Test-Path $BuildDir) {
        Remove-Item -Path $BuildDir -Recurse -Force
        Write-Host "Diretorio de build removido: $BuildDir" -ForegroundColor Green
    } else {
        Write-Host "Nada para limpar ($BuildDir nao existe)." -ForegroundColor Yellow
    }
}

switch ($Action) {
    "setup"   { Invoke-Setup }
    "compile" { Invoke-Compile }
    "upload"  { Invoke-Upload }
    "monitor" { Invoke-Monitor }
    "all"     { Invoke-Compile; Invoke-Upload }
    "clean"   { Invoke-Clean }
}

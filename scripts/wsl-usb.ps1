<#
.SYNOPSIS
    Auxiliar para listar, anexar (attach) e desconectar (detach) o ESP32-S3 JC4827W543 via usbipd-win no WSL2.

.DESCRIPTION
    Detecta automaticamente a interface USB nativa do ESP32-S3 (VID:PID 303a:1001,
    "USB JTAG/serial debug unit", "Espressif"), bem como conversores CH340, CP210x, FTDI e UART.

.EXAMPLE
    .\scripts\wsl-usb.ps1 -Action list
    .\scripts\wsl-usb.ps1 -Action attach
    .\scripts\wsl-usb.ps1 -Action attach -BusId 1-4
    .\scripts\wsl-usb.ps1 -Action detach -BusId 1-4
#>

[CmdletBinding()]
param(
    [ValidateSet("list", "attach", "detach")]
    [string]$Action = "list",

    [string]$BusId = ""
)

$ErrorActionPreference = "Stop"

function Resolve-Usbipd {
    $cmd = Get-Command "usbipd" -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }

    $defaultPath = "C:\Program Files\usbipd-win\usbipd.exe"
    if (Test-Path $defaultPath) {
        return $defaultPath
    }

    Write-Host ""
    Write-Host "[ERRO] 'usbipd-win' nao encontrado no Windows." -ForegroundColor Red
    Write-Host "Para gravar a placa pelo WSL2, instale o usbipd-win em um PowerShell como Administrador:" -ForegroundColor Yellow
    Write-Host "  winget install --exact dorssel.usbipd-win"
    Write-Host "Depois feche e reabra o terminal e execute este script novamente."
    exit 1
}

function Find-EspSerialBusId {
    param([string]$UsbipdExe)

    $output = & $UsbipdExe list
    $matchesList = @()

    foreach ($line in $output) {
        if ($line -match '^\s*(\d+-\d+(?:\.\d+)*)\s+(\S+)\s+(.+?)\s{2,}(Not shared|Shared|Attached)\s*$') {
            $id = $Matches[1]
            $vidPid = $Matches[2]
            $desc = $Matches[3]
            $state = $Matches[4]

            $isEspNative = ($vidPid -match '(?i)^303a:') -or ($desc -match '(?i)USB JTAG/serial debug unit|Espressif|ESP32')
            $isUsbBridge = ($desc -match '(?i)CH340|CH341|CP210|USB-SERIAL|Silicon Labs|QinHeng|FTDI|UART')

            if ($isEspNative -or $isUsbBridge) {
                $matchesList += [PSCustomObject]@{
                    BusId       = $id
                    VidPid      = $vidPid
                    Description = $desc
                    State       = $state
                }
            }
        }
    }

    if ($matchesList.Count -eq 1) {
        return $matchesList[0]
    }

    if ($matchesList.Count -gt 1) {
        Write-Host "[AVISO] Mais de um dispositivo ESP32/USB-Serial detectado. Informe -BusId explicitamente:" -ForegroundColor Yellow
        $matchesList | Format-Table -AutoSize
        exit 1
    }

    Write-Host "[ERRO] Nenhum ESP32-S3 (303a:1001 / JTAG) ou conversor USB-Serial (CH340/CP210x/UART) detectado automaticamente." -ForegroundColor Red
    Write-Host "Conecte o JC4827W543 via cabo USB-C de dados e verifique a lista abaixo (informe -BusId):" -ForegroundColor Yellow
    & $UsbipdExe list
    exit 1
}

$usbipd = Resolve-Usbipd

switch ($Action) {
    "list" {
        Write-Host "=== Dispositivos USB no Windows (usbipd) ===" -ForegroundColor Cyan
        & $usbipd list
    }

    "attach" {
        $detected = $null
        if ([string]::IsNullOrWhiteSpace($BusId)) {
            $detected = Find-EspSerialBusId -UsbipdExe $usbipd
            $BusId = $detected.BusId
            Write-Host "Dispositivo detectado: $($detected.Description) [$($detected.VidPid)] (BUSID $BusId, estado: $($detected.State))" -ForegroundColor Green
        }

        if ($detected -and $detected.State -eq "Not shared") {
            Write-Host "Compartilhando BUSID $BusId (requer PowerShell como Administrador na primeira vez)..." -ForegroundColor Yellow
            & $usbipd bind --busid $BusId
            if ($LASTEXITCODE -ne 0) {
                Write-Host "[ERRO] Execute uma unica vez em PowerShell como Administrador:" -ForegroundColor Red
                Write-Host "  usbipd bind --busid $BusId" -ForegroundColor Yellow
                exit 1
            }
        }

        Write-Host "Anexando BUSID $BusId ao WSL2..." -ForegroundColor Cyan
        & $usbipd attach --wsl --busid $BusId
        if ($LASTEXITCODE -ne 0) {
            throw "Falha ao anexar BUSID $BusId ao WSL2."
        }

        Start-Sleep -Seconds 1
        Write-Host "=== Portas seriais visiveis no WSL2 ===" -ForegroundColor Green
        & wsl bash -c 'ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null || echo "Nenhuma porta /dev/ttyACM* ou /dev/ttyUSB* visivel ainda."'
        Write-Host "Dica: no ESP32-S3 nativo (303a:1001), a porta no WSL2 costuma aparecer como /dev/ttyACM0." -ForegroundColor Cyan
    }

    "detach" {
        if ([string]::IsNullOrWhiteSpace($BusId)) {
            $detected = Find-EspSerialBusId -UsbipdExe $usbipd
            $BusId = $detected.BusId
        }

        Write-Host "Desconectando BUSID $BusId do WSL2..." -ForegroundColor Cyan
        & $usbipd detach --busid $BusId
        if ($LASTEXITCODE -ne 0) {
            throw "Falha ao desconectar BUSID $BusId."
        }
        Write-Host "Dispositivo devolvido ao Windows." -ForegroundColor Green
    }
}

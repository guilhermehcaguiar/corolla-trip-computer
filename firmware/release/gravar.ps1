# Grava ou monitora uma placa sem precisar compilar. Uso: ver README.md desta pasta.
param(
    [Parameter(Mandatory = $true, Position = 0)][ValidateSet('s3', 'c3')][string]$Placa,
    [string]$Porta,
    [switch]$Monitor
)
$ErrorActionPreference = 'Stop'

$python = Join-Path $PSScriptRoot '.venv\Scripts\python.exe'
if (-not (Test-Path $python)) {
    if (-not (Get-Command python -ErrorAction SilentlyContinue)) {
        throw 'Python nao encontrado. Instale o Python 3.10 ou mais novo e marque "Add to PATH".'
    }
    Write-Host 'Primeira vez: preparando o gravador (precisa de internet)...'
    & python -m venv (Join-Path $PSScriptRoot '.venv')
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao criar o ambiente Python.' }
}
& $python -c "import sys; from importlib.util import find_spec as f; sys.exit(not (f('esptool') and f('serial')))"
if ($LASTEXITCODE -ne 0) {
    & $python -m pip install --quiet --disable-pip-version-check 'esptool==5.7.0'
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao instalar o esptool. Confira a internet.' }
}

if (-not $Porta) {
    $portas = @(& $python -c "from serial.tools import list_ports as l; [print(p.device + '|' + p.description) for p in l.comports() if p.vid]")
    if ($portas.Count -eq 0) { throw 'Nenhuma placa encontrada. Confira o cabo USB (precisa ser de dados) e o driver.' }
    if ($portas.Count -gt 1) {
        $portas | ForEach-Object { Write-Host "  $_" }
        throw 'Ha mais de uma porta. Deixe so uma placa ligada ou informe a porta: -Porta COM5'
    }
    $Porta = $portas[0].Split('|')[0]
}
Write-Host "Placa: $Placa   Porta: $Porta"

if (-not $Monitor) {
    # O esptool recusa a gravacao se a placa conectada nao for a escolhida.
    $dir = Join-Path $PSScriptRoot $Placa
    & $python -m esptool --chip "esp32$Placa" --port $Porta --baud 460800 write-flash `
        0x0 (Join-Path $dir 'bootloader.bin') `
        0x8000 (Join-Path $dir 'partitions.bin') `
        0x10000 (Join-Path $dir 'firmware.bin')
    if ($LASTEXITCODE -ne 0) {
        throw 'Nao gravou. Segure BOOT, toque RST, solte BOOT e tente de novo.'
    }
    Write-Host 'Gravado. Para acompanhar, rode o mesmo comando com -Monitor.'
    exit 0
}
Write-Host 'Para sair: Ctrl+]'
& $python -m serial.tools.miniterm $Porta 115200

# Запуск контейнера на Windows 10/11 через Docker Desktop и X-сервер VcXsrv.
# Требуется: Docker Desktop (с WSL 2) и VcXsrv (https://sourceforge.net/projects/vcxsrv/).
#
# Обычный запуск:              .\scripts\run-windows.ps1
# С демонстрационными данными: .\scripts\run-windows.ps1 -Demo
param(
    [switch]$Demo
)

$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

if (-not (Get-Command docker -ErrorAction SilentlyContinue)) {
    Write-Host "Docker не найден. Установите Docker Desktop: https://www.docker.com/products/docker-desktop/" -ForegroundColor Red
    exit 1
}

docker info *> $null
if ($LASTEXITCODE -ne 0) {
    Write-Host "Docker Desktop не запущен. Запустите его и дождитесь окончания загрузки." -ForegroundColor Red
    exit 1
}

$vcxsrv = Join-Path $env:ProgramFiles "VcXsrv\vcxsrv.exe"
if (-not (Test-Path $vcxsrv)) {
    Write-Host "VcXsrv не найден. Установите его: https://sourceforge.net/projects/vcxsrv/" -ForegroundColor Red
    exit 1
}

if (-not (Get-Process vcxsrv -ErrorAction SilentlyContinue)) {
    # -ac: VcXsrv принимает подключения без авторизации, поэтому при первом запуске
    # в запросе брандмауэра Windows разрешите доступ только для частных сетей
    # (или запретите совсем: Docker Desktop подключается через локальный адаптер).
    Start-Process $vcxsrv -ArgumentList ":0", "-multiwindow", "-clipboard", "-wgl", "-ac"
    Start-Sleep -Seconds 2
}

New-Item -ItemType Directory -Force -Path "data\exports" | Out-Null

$env:ATTENDANCE_DEMO_DATA = if ($Demo) { "1" } else { "0" }

docker compose -f docker-compose.yml -f docker-compose.windows.yml up --build app

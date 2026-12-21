$ErrorActionPreference = "Stop"
$RootDir = Split-Path -Parent $PSScriptRoot
$BackendDir = Join-Path $RootDir "backend"
$FrontendDir = Join-Path $RootDir "frontend"
$Env:Path = "C:\msys64\ucrt64\bin;C:\src\flutter\bin;" + $Env:Path

if (-not (Test-Path (Join-Path $BackendDir "build\pawvia_server.exe"))) {
    Write-Host "Building PAWVIA C++17 backend..." -ForegroundColor Cyan
    Push-Location $BackendDir
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target pawvia_server
    Pop-Location
}

Write-Host "Starting PAWVIA C++17 API Server at http://localhost:8080 ..." -ForegroundColor Cyan
$backendProc = Start-Process -FilePath (Join-Path $BackendDir "build\pawvia_server.exe") `
    -ArgumentList "8080 pawvia.db" -WorkingDirectory $BackendDir -PassThru

Start-Sleep -Seconds 2
Write-Host "Backend health check: http://localhost:8080/api/health" -ForegroundColor Green
Write-Host "Built-in dashboard:   http://localhost:8080" -ForegroundColor Green

if (Get-Command flutter -ErrorAction SilentlyContinue) {
    Write-Host "Starting PAWVIA Flutter Web App (localhost mode) at http://localhost:8085 ..." -ForegroundColor Green
    Push-Location $FrontendDir
    flutter run -d chrome --web-port 8085 --dart-define=API_BASE_URL=http://localhost:8080/api
    Pop-Location
} else {
    Start-Process "http://localhost:8080"
    Wait-Process -Id $backendProc.Id
}

@echo off
:: =============================================================================
:: build.bat - Build lp-efi-test using Docker (Windows)
:: =============================================================================
::
:: Usage:
::   build.bat          -- build BOOTX64.EFI only
::   build.bat image    -- build BOOTX64.EFI + flashable .img
::   build.bat clean    -- remove build/ directory

setlocal

set IMAGE=lp-efi-test-builder
set TARGET=%1
if "%TARGET%"=="" set TARGET=all

:: Build the Docker image if needed
docker image inspect %IMAGE% >nul 2>&1
if errorlevel 1 (
    echo [INFO] Building Docker image...
    docker build -t %IMAGE% .
    if errorlevel 1 (
        echo [FAIL] Docker build failed.
        exit /b 1
    )
) else (
    echo [INFO] Using existing Docker image  ^(run 'docker rmi %IMAGE%' to rebuild^)
)

echo [INFO] Compiling ^(target: %TARGET%^)...
docker run --rm ^
    -v "%CD%:/src" ^
    -w /src ^
    %IMAGE% ^
    make %TARGET%

if errorlevel 1 (
    echo [FAIL] Build failed.
    exit /b 1
)

echo.
echo [INFO] Output files:
dir /b build\

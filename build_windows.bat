@echo off
echo ============================================
echo  ETHERNAL VST3 - Build para Windows
echo ============================================

REM Limpiar cache vieja
if exist build rmdir /s /q build
mkdir build

REM Detectar Visual Studio con vswhere
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion 2^>nul`) do set VS_VER=%%i

if "%VS_VER%"=="" (
    echo ERROR: Visual Studio no tiene el componente C++ instalado.
    echo Abrir Visual Studio Installer > Modificar > marcar "Desarrollo de escritorio con C++"
    pause & exit /b 1
)

set GEN=Visual Studio 17 2022
echo %VS_VER% | findstr /b "16." >nul && set GEN=Visual Studio 16 2019
echo Generador: %GEN% / Version: %VS_VER%

echo.
echo [1/2] Configurando CMake (descarga JUCE ~300MB, puede tardar)...
cmake -B build -G "%GEN%" -A x64 2>&1
if %errorlevel% neq 0 ( echo ERROR en cmake configure. & pause & exit /b 1 )

echo.
echo [2/2] Compilando Release...
cmake --build build --config Release 2>&1
if %errorlevel% neq 0 ( echo ERROR en compilacion. & pause & exit /b 1 )

echo.
echo Buscando Ethernal.vst3 generado...
set VST3_FILE=
for /r build %%f in (Ethernal.vst3) do (
    if exist "%%f" set VST3_FILE=%%f
)

if "%VST3_FILE%"=="" (
    echo No se encontro Ethernal.vst3. Contenido de build\:
    dir /s /b build\ | findstr /i vst
    pause & exit /b 1
)

echo Encontrado: %VST3_FILE%

set "DEST=C:\Program Files\Common Files\VST3"
if not exist "%DEST%" mkdir "%DEST%"

echo Copiando a %DEST%\...
xcopy /e /i /y "%VST3_FILE%" "%DEST%\Ethernal.vst3\" 2>&1
if %errorlevel% neq 0 (
    echo.
    echo ERROR de permisos. Ejecuta este .bat como Administrador:
    echo Clic derecho sobre build_windows.bat -> "Ejecutar como administrador"
    pause & exit /b 1
)

echo.
echo ============================================
echo  INSTALADO EN: %DEST%\Ethernal.vst3
echo.
echo  Ahora en FL Studio:
echo  Options -^> Manage plugins -^> Start scan
echo ============================================
pause

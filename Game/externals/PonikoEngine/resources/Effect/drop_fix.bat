@echo off
chcp 65001 >nul 2>&1
cd /d "%~dp0"

if "%~1"=="" (
    echo.
    echo   .efkefc ファイルをこの bat にドラッグ＆ドロップしてください。
    echo.
    echo   またはコマンドラインで:
    echo     python fix_efk.py input.efkefc
    echo     python fix_efk.py input.efkefc output.efkefc --prefix "長いパス/"
    echo.
    pause
    exit /b
)

python fix_efk.py %*
echo.
pause

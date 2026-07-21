@echo off
set "NEW_COMPILER=C:\Users\hamma\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin\g++.exe"
set "DEVCPP_COMPILER=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe"

if exist "%NEW_COMPILER%" (
    echo =======================================================
    echo           AERIUS FLIGHT BOOKING SYSTEM BUILDER         
    echo =======================================================
    echo [i] Found standard WinLibs compiler. Compiling main.cpp...
    "%NEW_COMPILER%" -std=c++17 main.cpp -o Aerius.exe
    if %ERRORLEVEL% equ 0 (
        echo [✔] Compilation successful! Starting Aerius.exe...
        echo -------------------------------------------------------
        Aerius.exe
    ) else (
        echo [✘] Compilation failed.
        pause
    )
) else if exist "%DEVCPP_COMPILER%" (
    echo =======================================================
    echo           AERIUS FLIGHT BOOKING SYSTEM BUILDER         
    echo =======================================================
    echo [i] Found Dev-C++ compiler. Compiling main.cpp...
    "%DEVCPP_COMPILER%" -std=c++17 main.cpp -o Aerius.exe
    if %ERRORLEVEL% equ 0 (
        echo [✔] Compilation successful! Starting Aerius.exe...
        echo -------------------------------------------------------
        Aerius.exe
    ) else (
        echo [✘] Compilation failed.
        pause
    )
) else (
    where g++ >nul 2>nul
    if %ERRORLEVEL% equ 0 (
        echo [i] Compiler found on PATH. Compiling main.cpp...
        g++ -std=c++17 main.cpp -o Aerius.exe
        if %ERRORLEVEL% equ 0 (
            echo [✔] Compilation successful! Starting Aerius.exe...
            echo -------------------------------------------------------
            Aerius.exe
        ) else (
            echo [✘] Compilation failed.
            pause
        )
    ) else (
        echo [✘] No C++ compiler was detected.
        echo Please open main.cpp inside Dev-C++ IDE and press F11 to compile/run.
        pause
    )
)

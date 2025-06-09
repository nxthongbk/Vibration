@echo off
setlocal

:: --- STEP 1: Check Python ---
python --version >nul 2>&1
IF %ERRORLEVEL% NEQ 0 (
    echo Python not found. Installing Python...

    :: --- STEP 2: Download Python Installer ---
    powershell -Command "Invoke-WebRequest -Uri https://www.python.org/ftp/python/3.12.2/python-3.12.2-amd64.exe -OutFile python-installer.exe"

    :: --- STEP 3: Install Python Silently ---
    python-installer.exe /quiet InstallAllUsers=1 PrependPath=1 Include_test=0

    IF %ERRORLEVEL% NEQ 0 (
        echo Python installation failed!
        pause
        exit /b 1
    )
)

:: --- STEP 4: Run Python script ---
echo Running Config.py on COM60...
python Config.py COM60
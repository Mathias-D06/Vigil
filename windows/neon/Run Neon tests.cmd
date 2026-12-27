@echo off
rem Runs the feature tests on this PC, then asks Gemini 4 Neon to review them and the code.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0neon.ps1" %*
pause

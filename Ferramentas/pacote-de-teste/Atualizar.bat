@echo off
title Atualizar o DPI Bullet Hell
cd /d "%~dp0"
if not exist "Atualizador\atualizar.ps1" echo Extraia o zip inteiro numa pasta antes de atualizar.& pause & exit /b 1
rem Numa linha so: a atualizacao troca este arquivo, e o cmd le o .bat linha a linha enquanto roda.
powershell -NoProfile -ExecutionPolicy Bypass -File "Atualizador\atualizar.ps1" %* & pause & exit /b

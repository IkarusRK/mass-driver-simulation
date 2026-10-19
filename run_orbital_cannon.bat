@echo off
title SISTEMA DE DISPARO ELETROMAGNETICO ORBITAL // AEMDA ALCANTARA
chcp 65001 > nul
mode con: cols=115 lines=38
cls
color 0B
python orbital_cannon.py
if errorlevel 1 pause

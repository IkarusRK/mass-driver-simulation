@echo off
title CONJUNCAO ORBITAL - SERVIDOR WEB
echo ===============================================================
echo     CONJUNCAO ORBITAL - EXPERIENCIA DE SCROLLYTELLING
echo ===============================================================
echo [INFO] Abrindo o navegador em: http://localhost:3000
echo [INFO] Para encerrar o servidor, feche esta janela.
echo ===============================================================

start "" http://localhost:3000
python -m http.server 3000 --directory web

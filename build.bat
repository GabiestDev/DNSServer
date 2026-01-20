@echo off
echo Compilando Servidor DNS...
g++ src/*.cpp -o bin/dns_server.exe -I include -lstdc++ -lws2_32
if %errorlevel% neq 0 (
    echo [ERRO] Falha na compilacao.
) else (
    echo [SUCESSO] Criado em bin/dns_server.exe
)

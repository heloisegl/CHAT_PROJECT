#!/bin/bash

echo "Iniciando teste de múltiplos clientes..."

# Compila o projeto
make clean && make all
if [ $? -ne 0 ]; then
    echo "Falha na compilação. Abortando teste."
    exit 1
fi

# Inicia o servidor em background
./bin/server &
SERVER_PID=$!
echo "Servidor iniciado com PID: $SERVER_PID"

# Aguarda o servidor iniciar
sleep 1

# Inicia 3 clientes em background
# O comando '< <(echo ...)' simula a digitação do usuário
./bin/client 127.0.0.1 8080 < <(echo "Alice"; echo "Oi pessoal!"; sleep 1; echo "/quit") &
./bin/client 127.0.0.1 8080 < <(echo "Beto"; echo "Tudo bem?"; sleep 2; echo "/quit") &
./bin/client 127.0.0.1 8080 < <(echo "Carla"; echo "Olá!"; sleep 1; echo "/quit") &

echo "Clientes iniciados. Aguardando 5 segundos para interação..."
sleep 5

# Finaliza o servidor
echo "Finalizando o servidor..."
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null

echo "Teste finalizado."
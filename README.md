# Projeto de Chat Cliente-Servidor - Etapa 2

Este projeto implementa um sistema de chat simples utilizando sockets TCP, com um servidor que retransmite mensagens para múltiplos clientes.

## Como Compilar e Executar

1.  **Compilar tudo:** `make all`
2.  **Iniciar o Servidor (em um terminal):** `./bin/server`
3.  **Iniciar um Cliente (em outro terminal):** `./bin/client 127.0.0.1 8080`

## Teste Automatizado

Para simular múltiplos clientes, dê permissão de execução e rode o script:
`chmod +x test_clients.sh`
`./test_clients.sh`
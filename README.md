# Projeto Final: Chat Cliente-Servidor em C++

Este projeto implementa um sistema de chat robusto e concorrente utilizando sockets TCP. O servidor gerencia múltiplos clientes em threads separadas e a comunicação é registrada por uma biblioteca de logging thread-safe.

## Funcionalidades

-   **Servidor Concorrente:** Capaz de lidar com múltiplos clientes simultaneamente.
-   **Cliente Interativo:** Interface de linha de comando para envio e recebimento de mensagens.
-   **Logging Thread-Safe:** Todas as ações importantes são registradas sem conflitos de concorrência.
-   **Gerenciamento de Recursos (RAII):** Sockets são fechados automaticamente para prevenir vazamentos.
-   **Desligamento Controlado:** O servidor pode ser finalizado com `Ctrl+C` de forma segura, sem deixar threads órfãs.

## Como Compilar e Executar

1.  **Compilar tudo:**
    ```bash
    make all
    ```
2.  **Iniciar o Servidor (em um terminal):**
    ```bash
    ./bin/server
    ```
3.  **Iniciar um Cliente (em outro terminal):**
    ```bash
    ./bin/client 127.0.0.1 8080
    ```

## Documentação

O relatório técnico completo do projeto, incluindo o diagrama de sequência, mapeamento de requisitos e a análise de desenvolvimento com IA, pode ser encontrado no arquivo:
**[RELATORIO_TECNICO.md](relatorio_tecnico.md)**
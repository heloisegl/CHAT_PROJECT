# Projeto de Chat Cliente-Servidor - Etapa 1

## Arquitetura da Biblioteca `libtslog`

A `libtslog` é uma biblioteca de logging thread-safe projetada para ser simples e eficiente, usando o padrão Singleton e `std::mutex` para garantir a segurança em ambientes concorrentes.

### Como Compilar e Testar o Logger

1.  **Compilar o teste:** `make test`
2.  **Executar o teste:** `./bin/test_logger`
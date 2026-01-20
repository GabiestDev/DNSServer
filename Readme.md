# DNS Firewall Server

Um servidor DNS firewall desenvolvido em C++ que funciona como um proxy DNS com capacidades de bloqueio e cache local.

## 📋 Características

- **Firewall de Domínios**: Bloqueia domínios listados em `blacklist.txt` respondendo com `0.0.0.0` (sinkhole)
- **Cache Local**: Responde consultas de domínios conhecidos em `dns.txt` sem precisar consultar DNS upstream
- **Forwarder DNS**: Encaminha consultas desconhecidas para Google DNS (`8.8.8.8:53`)
- **Rápida Busca em Blacklist**: Utiliza `std::set` para busca $O(\log n)$ em domínios bloqueados
- **Servidor UDP**: Funciona na porta `8888`

## 🏗️ Estrutura do Projeto

```
├── src/
│   ├── main.cpp              # Servidor principal
│   └── DNSPacket.cpp         # Parser de pacotes DNS
├── include/
│   └── DNSPacket.h           # Header do parser DNS
├── bin/                      # Executáveis compilados
├── blacklist.txt             # Domínios a bloquear
├── dns.txt                   # Cache local (domínio -> IP)
└── build.bat                 # Script de compilação
```

## 🔧 Compilação

Execute o arquivo `build.bat`:

```bat
build.bat
```

Ou compile manualmente:

```bash
g++ src/*.cpp -o bin/dns_server.exe -I include -lstdc++ -lws2_32
```

## 🚀 Uso

1. Configure os domínios bloqueados em [`blacklist.txt`](blacklist.txt)
2. Configure o cache local de domínios em [`dns.txt`](dns.txt) (formato: `domínio IP`)
3. Execute o servidor:

```bash
bin/dns_server.exe
```

O servidor ficará escutando na porta `8888`.

## 📁 Configuração

### blacklist.txt
Domínios a serem bloqueados (um por linha):
```txt
facebook.com
ads.google.com
tiktok.com
```

### dns.txt
Cache local no formato `domínio IP` (separados por espaço):
```txt
google.com      142.250.78.142
meupc.local     127.0.0.1
```

## 🔄 Fluxo de Processamento

1. **Bloqueio (Blacklist)**: Se o domínio está em [`blacklist.txt`](blacklist.txt), responde com `0.0.0.0`
2. **Cache Local**: Se o domínio está em [`dns.txt`](dns.txt), responde com o IP local
3. **Forwarder**: Caso contrário, encaminha para Google DNS (`8.8.8.8:53`)

## 📝 Componentes Principais

- **[`main.cpp`](src/main.cpp)**: Servidor DNS e lógica principal
- **[`DNSPacket.cpp`](src/DNSPacket.cpp)**: Parser de pacotes DNS
- **[`DNSPacket.h`](include/DNSPacket.h)**: Estruturas e headers DNS

## ⚙️ Requisitos

- **Windows** (usa WinSock2)
- **GCC** (g++)
- **Bibliotecas**: ws2_32 (Windows Sockets)

## 📊 Exemplo de Saída

```
=== DNS FIREWALL RODANDO (PORTA 8888) ===
[INIT] Blacklist carregada com 5 dominios proibidos.
   [QUERY] Perguntaram por: facebook.com
    [BLOQUEADO] Tentativa de acesso a: facebook.com
   [QUERY] Perguntaram por: google.com
    [LOCAL] google.com -> 142.250.78.142
   [QUERY] Perguntaram por: github.com
    [INTERNET] Buscando github.com...
```

## 🔒 Segurança

- Respostas para domínios bloqueados: `0.0.0.0` (sinkhole)
- Timeout de 2 segundos para respostas upstream
- Suporte a compressão básica de nomes DNS
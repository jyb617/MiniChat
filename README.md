# MiniChat

MiniChat is a small Linux C++17 TCP chat project. It contains an epoll-based
server and a terminal client.

## Features

- Multiple clients
- Nickname login
- Group messages
- Private messages
- Online user list
- Quit notifications
- Simple newline-delimited text protocol

## Protocol

Each packet is one line:

```text
TYPE|FROM|TO|CONTENT\n
```

Examples:

```text
LOGIN|alice||alice
GROUP|alice||hello everyone
PRIVATE|alice|bob|hello bob
LIST|alice||
QUIT|alice||
```

## Build

```bash
mkdir -p build
cd build
cmake ..
make
```

## Run

Start the server:

```bash
./chat_server 0.0.0.0 8888
```

Start clients in different terminals:

```bash
./chat_client 127.0.0.1 8888
```

Client commands:

```text
/help
/list
/all hello everyone
/to bob hello bob
/quit
```

Plain text input is treated as a group message.

<p align="center">
  <img src="https://raw.githubusercontent.com/ayogun/42-project-badges/main/badges/ft_irce.png" alt="ft_irc badge" width="150"/>
</p>

<h1 align="center">🌐 ft_IRC</h1>

<p align="center">
  <b>Un servidor IRC escrito en C++98</b><br>
  <i>Proyecto del cursus de 42</i>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C++98-blue?style=for-the-badge&logo=c%2B%2B" alt="C++98"/>
  <img src="https://img.shields.io/badge/Standard-RFC%201459%20%7C%202812-green?style=for-the-badge" alt="RFC"/>
  <img src="https://img.shields.io/badge/42-Project-000000?style=for-the-badge&logo=42" alt="42 Project"/>
</p>

---

## 📖 Descripción

**ft_IRC** es un servidor de Internet Relay Chat (IRC) implementado desde cero en **C++98**, siguiendo las especificaciones de los estándares **RFC 1459** y **RFC 2812**. Este proyecto forma parte del **Ring 5** del cursus de 42 y tiene como objetivo comprender el funcionamiento de los protocolos de red, la programación de sockets, y la gestión de múltiples conexiones simultáneas.

El servidor es capaz de manejar múltiples clientes de forma concurrente utilizando `poll()` para multiplexar las operaciones de E/S, sin necesidad de multithreading.

---

## ✨ Características

### 🔐 Autenticación y Registro
- Conexión protegida por contraseña
- Sistema de registro en tres pasos: `PASS` → `NICK` → `USER`
- Validación de nicknames únicos
- Gestión de prefijos IRC (nick!user@host)

### 💬 Comunicación
- Mensajes privados entre usuarios (`PRIVMSG`)
- Mensajes a canales
- Broadcast de mensajes a todos los miembros de un canal

### 📢 Gestión de Canales
- Creación dinámica de canales
- Sistema de operadores con privilegios
- Comandos completos: `JOIN`, `PART`, `TOPIC`, `KICK`, `INVITE`
- Limpieza automática de canales vacíos

### ⚙️ Modos de Canal
| Modo | Flag | Descripción |
|------|------|-------------|
| Invite-only | `+i` / `-i` | Solo usuarios invitados pueden unirse |
| Topic restricted | `+t` / `-t` | Solo operadores pueden cambiar el topic |
| Key (password) | `+k <key>` / `-k` | Requiere contraseña para unirse |
| Operator | `+o <nick>` / `-o <nick>` | Otorga/revoca privilegios de operador |
| User limit | `+l <num>` / `-l` | Limita el número máximo de usuarios |

### 🔄 Otras Funcionalidades
- Soporte para `PING`/`PONG` (keep-alive)
- Desconexión limpia con `QUIT`
- Manejo graceful de señales (`SIGINT`, `SIGTERM`)
- Compatible con clientes IRC estándar (probado con **HexChat**, **irssi**, **nc**)

---

## 🤖 Bonus: Bot IRC

El servidor incluye un **bot interactivo** que responde a comandos enviados por mensaje privado.

### Comandos del Bot
| Comando | Descripción |
|---------|-------------|
| `!help` | Muestra la lista de comandos disponibles |
| `!time` | Muestra la hora actual del servidor |
| `!hi` | Saluda al usuario |
| `!joke` | Cuenta un chiste |
| `!channels` | Lista todos los canales existentes |
| `!mychannels` | Lista los canales donde el usuario está presente |
| `!buddies` | Lista los compañeros en los canales compartidos |

**Uso:** `PRIVMSG bot :!comando`

---

## 🏗️ Arquitectura

```
┌───────────────────────────────────────────────────────────────────────────┐
│                              ft_IRC Server                                │
├───────────────────────────────────────────────────────────────────────────┤
│                                                                           │
│  ┌─────────────┐     ┌─────────────┐     ┌─────────────┐                  │
│  │   Client 1  │     │   Client 2  │     │   Client N  │                  │
│  └──────┬──────┘     └──────┬──────┘     └──────┬──────┘                  │
│         │                   │                   │                         │
│         └───────────────────┴───────────────────┘                         │
│                             │                                             │
│                             ▼                                             │
│                    ┌────────────────┐                                     │
│                    │     poll()     │  ← Multiplexor de E/S               │
│                    └────────┬───────┘                                     │
│                             │                                             │
│         ┌───────────────────┼───────────────────┐                         │
│         │                   │                   │                         │
│         ▼                   ▼                   ▼                         │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐                    │
│  │   Server    │    │   Parser    │    │  Executor   │                    │
│  │  (Sockets)  │ →  │ (RFC 1459)  │ →  │ (Commands)  │                    │
│  └─────────────┘    └─────────────┘    └──────┬──────┘                    │
│                                               │                           │
│                     ┌─────────────────────────┼─────────────────────────┐ │
│                     │                         │                         │ │
│                     ▼                         ▼                         ▼ │
│              ┌─────────────┐          ┌─────────────┐          ┌─────────┐│
│              │   Client    │          │   Channel   │          │   Bot   ││
│              │  (Estado)   │          │  (Grupos)   │          │ (Bonus) ││
│              └─────────────┘          └─────────────┘          └─────────┘│
│                                                                           │
└───────────────────────────────────────────────────────────────────────────┘
```

### Estructura del Proyecto

```
ft_irc/
├── Makefile                 # Sistema de compilación
├── includes/
│   ├── Server.hpp          # Core del servidor (sockets, poll)
│   ├── Client.hpp          # Representación de usuarios conectados
│   ├── Channel.hpp         # Gestión de canales IRC
│   ├── Parser.hpp          # Parser de mensajes IRC (RFC 1459)
│   ├── CommandExecutor.hpp # Dispatcher de comandos
│   ├── Bot.hpp             # Bot IRC (bonus)
│   ├── Signal.hpp          # Manejo de señales UNIX
│   └── irc.hpp             # Constantes y códigos de respuesta
└── SRCS/
    ├── main.cpp            # Entry point y loop principal
    ├── Server.cpp          # Implementación del servidor
    ├── Client.cpp          # Gestión de clientes
    ├── Channel.cpp         # Lógica de canales
    ├── Parser.cpp          # Parsing de mensajes
    ├── CommandExecutor.cpp # Ejecución de comandos IRC
    ├── Bot.cpp             # Implementación del bot
    ├── Signal.cpp          # Handlers de señales
    ├── parameter_validations.cpp  # Validación de argumentos
    └── styling.cpp         # ASCII art y salida formateada
```

---

## 🔧 Implementación Técnica

### Multiplexación con poll()
El servidor utiliza `poll()` para monitorear múltiples file descriptors simultáneamente en un único hilo, evitando bloqueos y permitiendo manejar cientos de conexiones de forma eficiente.

```cpp
// Arquitectura I/O
┌───────────────┐         ┌───────────────┐         ┌───────────────┐
│   Client 1    │         │   Client 2    │         │   Client N    │
└───────┬───────┘         └───────┬───────┘         └───────┬───────┘
        │                         │                         │
        └─────────────────────────┴─────────────────────────┘
                         │
                         ▼
                  ┌───────────────┐
                  │    poll()     │ ← Espera eventos en todos los sockets
                  └───────┬───────┘
                          │
                          ▼
                  ┌───────────────┐
                  │    SERVER     │ ← Procesa eventos uno por uno
                  └───────────────┘
```

### Flujo de Registro IRC
```
┌─────────────┐    PASS    ┌─────────────┐    NICK    ┌─────────────┐
│  CONNECTED  │ ────────── │  PASS_OK    │ ────────── │   NICK_OK   │
└─────────────┘            └─────────────┘            └──────┬──────┘
                                                             │ USER
                                                             ▼
                                                      ┌─────────────┐
                                                      │ REGISTERED  │
                                                      └─────────────┘
```

### Parser RFC 1459
Parseo completo de mensajes IRC siguiendo el formato:
```
[:prefix] <command> [param1] [param2] ... [:trailing]
```

### Patrón Command
Uso del patrón Command para el dispatch de comandos IRC, permitiendo extensibilidad fácil mediante un mapa de funciones.

---

## 🚀 Instalación y Uso

### Requisitos
- Compilador C++ compatible con C++98 (g++, clang++)
- Sistema operativo Unix-like (Linux, macOS)
- Make

### Compilación
```bash
cd ft_irc
make
```

### Ejecución
```bash
./ircserv <port> <password>
```

**Ejemplo:**
```bash
./ircserv 6667 mypassword
```

### Conexión con un Cliente IRC

#### Usando nc (netcat)
```bash
nc localhost 6667
PASS mypassword
NICK mynick
USER myuser 0 * :My Real Name
JOIN #general
PRIVMSG #general :Hello world!
```

#### Usando HexChat/irssi
1. Añadir servidor: `localhost/6667`
2. Configurar contraseña del servidor: `mypassword`
3. Conectar

### Comandos Make
| Comando | Descripción |
|---------|-------------|
| `make` | Compila el proyecto |
| `make clean` | Elimina archivos objeto |
| `make fclean` | Elimina todos los archivos generados |
| `make re` | Recompilación completa |

---

## 📋 Lista de Comandos Implementados

### Registro y Conexión
| Comando | Sintaxis | Descripción |
|---------|----------|-------------|
| `PASS` | `PASS <password>` | Autentica al cliente |
| `NICK` | `NICK <nickname>` | Establece el nickname |
| `USER` | `USER <user> <host> <server> :<realname>` | Completa el registro |

### Gestión de Canales
| Comando | Sintaxis | Descripción |
|---------|----------|-------------|
| `JOIN` | `JOIN <#channel> [key]` | Une al usuario a un canal |
| `PART` | `PART <#channel> [:reason]` | Abandona un canal |
| `TOPIC` | `TOPIC <#channel> [new topic]` | Ver/cambiar topic |
| `INVITE` | `INVITE <nick> <#channel>` | Invita a un usuario |
| `KICK` | `KICK <#channel> <nick> [:reason]` | Expulsa a un usuario |
| `MODE` | `MODE <#channel> <modes> [params]` | Modifica modos del canal |

### Comunicación
| Comando | Sintaxis | Descripción |
|---------|----------|-------------|
| `PRIVMSG` | `PRIVMSG <target> :<message>` | Envía mensaje privado o a canal |

### Otros
| Comando | Sintaxis | Descripción |
|---------|----------|-------------|
| `PING` | `PING <token>` | Keep-alive |
| `QUIT` | `QUIT [:message]` | Desconexión limpia |

---

## 📚 ¿Qué se Aprende en Este Proyecto?

### Redes y Sockets
- Creación y gestión de sockets TCP/IP
- Arquitectura cliente-servidor
- Protocolos de comunicación (IRC según RFC 1459/2812)
- Manejo de direcciones IP y puertos

### Programación de Sistemas
- Multiplexación de E/S con `poll()`
- Manejo de señales UNIX (`SIGINT`, `SIGTERM`)
- Programación no bloqueante
- Gestión de file descriptors

### C++ Avanzado
- Programación orientada a objetos en C++98
- Uso de contenedores STL (`std::map`, `std::vector`, `std::set`)
- Patrones de diseño (Command Pattern)
- Manejo de memoria y buffers

### Conceptos de Protocolo
- Parsing de mensajes según RFC
- Máquinas de estado (registro de usuario)
- Códigos de respuesta numéricos IRC
- Broadcast de mensajes

### Buenas Prácticas
- Código modular y mantenible
- Documentación inline
- Manejo de errores robusto
- Desconexión y limpieza graceful

---

## 🧪 Testing

El servidor ha sido probado con:
- **HexChat** - Cliente IRC gráfico
- **irssi** - Cliente IRC de terminal
- **nc (netcat)** - Para pruebas manuales de protocolo
- Múltiples conexiones simultáneas

---

## 👥 Autores

<table>
  <tr>
    <td align="center">
      <a href="https://github.com/ChrisHanin">
        <img src="https://github.com/ChrisHanin.png" width="100px;" alt="Christophe Hanin"/><br />
        <sub><b>Christophe Hanin</b></sub>
      </a><br />
      <sub>chanin @ 42</sub>
    </td>
    <td align="center">
      <a href="https://github.com/x65juan56x">
        <img src="https://github.com/x65juan56x.png" width="100px;" alt="Juan Mondón"/><br />
        <sub><b>Juan Mondón</b></sub>
      </a><br />
      <sub>jmondon @ 42</sub>
    </td>
    <td align="center">
      <a href="https://github.com/hmangam78">
        <img src="https://github.com/hmangam78.png" width="100px;" alt="Hector Manuel Gamiz Gallardo"/><br />
        <sub><b>Hector M. Gamiz Gallardo</b></sub>
      </a><br />
      <sub>hgamiz-g @ 42</sub>
    </td>
  </tr>
</table>

---

## 📜 Referencias

- [RFC 1459 - Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2812 - Internet Relay Chat: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [42 Cursus](https://42.fr/en/the-program/software-engineer-degree/)

---

## 📄 Licencia

Este proyecto es parte del cursus de 42 y está sujeto a las reglas de la escuela.

---

<p align="center">
  <i>Desarrollado con ❤️ en 42</i>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Made%20with-C++98-00599C?style=flat&logo=c%2B%2B" alt="Made with C++98"/>
  <img src="https://img.shields.io/badge/Made%20at-42-000000?style=flat" alt="Made at 42"/>
</p>

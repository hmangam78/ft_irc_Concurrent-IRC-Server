/*╔═════════════════════════════════════════════════════════════════════════╗*/
/*║                                                                         ║*/
/*║         ██╗    ███████╗████████╗       ██╗██████╗  ██████╗              ║*/
/*║        ██╔╝    ██╔════╝╚══██╔══╝       ██║██╔══██╗██╔════╝              ║*/
/*║       ██╔╝     █████╗     ██║          ██║██████╔╝██║                   ║*/
/*║      ██╔╝      ██╔══╝     ██║          ██║██╔══██╗██║                   ║*/
/*║     ██╔╝       ██║        ██║    ██╗   ██║██║  ██║╚██████╗              ║*/
/*║     ╚═╝        ╚═╝        ╚═╝    ╚═╝   ╚═╝╚═╝  ╚═╝ ╚═════╝              ║*/
/*║                                                                         ║*/
/*║                        42 Network Project                               ║*/
/*║                                                                         ║*/
/*║   Authors: chanin, hgamiz-g, jmondon                                    ║*/
/*║                                                                         ║*/
/*╚═════════════════════════════════════════════════════════════════════════╝*/

#include "../includes/CommandExecutor.hpp"
#include "../includes/Server.hpp"
#include "../includes/Channel.hpp"
#include "../includes/Bot.hpp"
#include <sstream>
#include <cctype>


/*
** ==========================================================================
** CONSTRUCTOR - Initializes the command map
** ==========================================================================
**
** Registers all IRC commands that the server can handle.
** Each entry in the map associates the command name (string) with
** a pointer to its corresponding handler function.
**
** DESIGN PATTERN: Command Pattern
** -------------------------------
** Instead of a giant switch-case like:
**   if (cmd == "NICK") cmdNICK();
**   else if (cmd == "USER") cmdUser();
**   ...
**
** We use a map that allows:
** - O(log n) handler lookup
** - Adding new commands without modifying execute()
** - Cleaner and more maintainable code
**
** MEMBER FUNCTION POINTER SYNTAX:
** -------------------------------
** &CommandExecutor::cmdPASS
**   ^^^^^^^^^^^^^^^^^^^^^^^^^^── Address of the member function
**
** To call it later:
**   (this->*handler)(client, msg)
**         ^^─────────────────────── Dereferences the pointer and executes it
*/

CommandExecutor::CommandExecutor(Server* server): _server(server)
{
	// Register all available commands in the map
	// Format: _commandMap["COMMAND"] = &CommandExecutor::handlerFunction;
    
	_commandMap["PASS"] = &CommandExecutor::cmdPASS;       // Authentication
	_commandMap["NICK"] = &CommandExecutor::cmdNICK;       // Set nickname
	_commandMap["USER"] = &CommandExecutor::cmdUSER;       // Complete registration
	_commandMap["PING"] = &CommandExecutor::cmdPING;       // Check if server is ON
	_commandMap["JOIN"] = &CommandExecutor::cmdJOIN;       // Join channel
	_commandMap["PRIVMSG"] = &CommandExecutor::cmdPRIVMSG; // Messages
	_commandMap["PART"] = &CommandExecutor::cmdPART;
	_commandMap["KICK"] = &CommandExecutor::cmdKICK;
	_commandMap["TOPIC"] = &CommandExecutor::cmdTOPIC;
	_commandMap["INVITE"] = &CommandExecutor::cmdINVITE;
	_commandMap["MODE"] = &CommandExecutor::cmdMODE;
	_commandMap["QUIT"] = &CommandExecutor::cmdQUIT;
	_commandMap["WHO"] = &CommandExecutor::cmdWHO;

	// To add more commands in the future:
	// _commandMap["MODE"] = &CommandExecutor::cmdMODE;
	// ...
}


/*
** ==========================================================================
** MAIN METHOD: execute()
** ==========================================================================
**
** Executes an IRC command that has already been parsed by Parser::parse().
**
** EXECUTION FLOW:
** --------------
** 1. Look up the command in the _commandMap
** 2. If not found → ERR_UNKNOWNCOMMAND (421)
** 3. Check if the command requires full registration
**    - PASS, NICK, USER, PING → do NOT require (part of registration)
**    - All other commands → DO require full registration
** 4. If registration is required but client is not registered → ERR_NOTREGISTERED (451)
** 5. Execute the command handler via member function pointer
**
** EXAMPLE:
** --------
** Input: msg.command = "PRIVMSG", msg.params = ["#channel", "Hello"]
**
** Step 1: Looks up "PRIVMSG" in _commandMap → finds &CommandExecutor::cmdPRIVMSG
** Step 2: Checks requiresRegistration("PRIVMSG") → true
** Step 3: Checks client.isRegistered() → if false, error 451
** Step 4: Executes (this->*cmdPRIVMSG)(client, msg)
*/

void	CommandExecutor::execute(Client& client, IRCMessage& msg)
{
	// Step 1: Search for the command in the map
	std::map<std::string, CommandHandler>::iterator it = _commandMap.find(msg.command);

	if (it == _commandMap.end())
	{
		// Unknown or unimplemented command
		// ERR_UNKNOWNCOMMAND (421): <nickname> <command> :Unknown command
		sendReply(client, formatReply(ERR_UNKNOWNCOMMAND, client, msg.command, ":Unknown command"));
		return;
	}
	
	// Step 2: Check if the command requires full registration
	if (requiresRegistration(client, msg.command))
	{
		// Client has not completed PASS + NICK + USER
		// ERR_NOTREGISTERED (451): :You have not registered
		sendReply(client, formatReply(ERR_NOTREGISTERED, client, ":You have not registered"));
		return;
	}

	// Step 3: Call the command handler using the member function pointer
	// Syntax: (object->*member_function_pointer)(arguments)
	(this->*(it->second))(client, msg);
}

/*
** ==========================================================================
** COMMAND: NICK - Set or change nickname
** ==========================================================================
**
** Syntax: NICK <nickname>
**
** Sets the user's nickname. This is part of the registration process.
** It can also be used to change the nickname after registration.
**
** VALIDATIONS:
** ─────────────
** 1. Must have a parameter (the nickname)
** 2. The nickname must follow IRC rules (Parser::isValidNickname):
**    - 1-9 characters (RFC 1459, though we could extend)
**    - First character: letter or IRC special character
**    - Rest: letters, numbers, '-', or IRC special characters
** 3. Must not already be in use by another client (TODO: implement)
**
** CASES:
** ──────
** A) First time (registration): Sets hasNick = true
**    - If PASS and USER are already set → send welcome (001, 002, 003)
**
** B) Nickname change: Notifies the client and should notify all
**    users sharing channels with them (TODO: implement broadcast)
**
** RFC 2812 ERRORS:
** ────────────────
** 431 ERR_NONICKNAMEGIVEN  :No nickname given
** 432 ERR_ERRONEUSNICKNAME <nick> :Erroneous nickname
** 433 ERR_NICKNAMEINUSE    <nick> :Nickname is already in use
*/

void CommandExecutor::cmdNICK(Client& client, IRCMessage& msg)
{
	// Validation 1: Does it have a parameter?
	if (msg.params.empty())
	{
		// ERR_NONICKNAMEGIVEN (431)
		sendReply(client, formatReply(ERR_NONICKNAMEGIVEN, client, ":No nickname given"));
		return;
	}

	
	std::string newNick = msg.params[0];
	if (newNick == client.getNickname())
		return;
	
	// Validation 2: Is the nickname valid according to RFC?
	if (!Parser::isValidNickname(newNick))
	{
		// ERR_ERRONEUSNICKNAME (432)
		sendReply(client, formatReply(ERR_ERRONEUSNICKNAME, client, newNick, ":Erroneous nickname"));
		return;
	}
	
	// Validation 3: Is it already in use by another client?
	if (_server->isNickNameInUse(newNick))
	{
		sendReply(client, formatReply(ERR_NICKNAMEINUSE, client, newNick, ":Nickname is already in use"));
		return ;
	}

	// OK: Assign the new nickname
	std::string oldNick = client.getNickname();
	client.setNickname(newNick);
	client.setHasNick(true);

	// Determine if this is the first time or a nickname change
	if (oldNick.empty() || oldNick == "*")  // "*" is the default placeholder
	{
		// CASE A: First time setting the nickname
		// If PASS + USER are already completed, now fully registered
		// Otherwise, just wait for USER to be completed
		if (client.isRegistered())
		{
			sendWelcome(client);  // Send messages 001, 002, 003
		}
	}
	else
	{
		// CASE B: Nickname change
		// Format: :oldnick!user@host NICK :newnick
		sendReply(client, ":" + oldNick + "!" + client.getUsername() + "@" + client.getIp() + " NICK :" + newNick);
		std::map<std::string, Channel>& channels = _server->getChannels();
		for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end(); ++it)
		{
			if (it->second.isMember(&client))
			{
				std::string nickMsg = ":" + oldNick + "!" + client.getUsername() + "@" + client.getIp() + " NICK :" + newNick;
				it->second.broadcast(nickMsg);
			}
		}
	}
}

/*
** ==========================================================================
** AUXILIARY METHODS
** ==========================================================================
*/


/*
** sendReply() - Sends an IRC reply to the client
** ------------------------------------------------
**
** Automatically appends \r\n at the end (IRC line terminator)
** and sends the message through the client's socket.
**
** All IRC messages MUST end with \r\n according to the RFC.
**
** EXAMPLE:
** --------
** sendReply(client, ":ircserver 001 pepe :Welcome")
**   → Sends: ":ircserver 001 pepe :Welcome\r\n"
*/

void CommandExecutor::sendReply(Client& client, const std::string& reply)
{
	std::string fullReply = reply + "\r\n";
	send(client.getFd(), fullReply.c_str(), fullReply.length(), 0);
}

std::string CommandExecutor::formatReply(const std::string& code, Client& client, const std::string& message)
{
	return (":" + std::string(SERVER_NAME) + " " + code + " " + client.getNickname() + " " + message);
}

std::string CommandExecutor::formatReply(const std::string& code, Client& client, const std::string& param, const std::string& message)
{
	return (":" + std::string(SERVER_NAME) + " " + code + " " + client.getNickname() + " " + param + " " + message);
}


/*
** requiresRegistration() - Checks if a command requires full registration
** ---------------------------------------------------------------
**
** Commands that do NOT require registration (part of the connection process):
** - PASS: Server password authentication
** - NICK: Set nickname (part of registration)
** - USER: Set username and realname (completes registration)
** - PING: Keep-alive (server may ping before registration)
**
** All other commands (JOIN, PRIVMSG, MODE, KICK, etc.) DO require
** the client to be fully registered (PASS + NICK + USER).
**
** RETURNS:
** --------
** true:  The command requires registration AND the client is NOT registered
** false: The command does not require registration OR the client is already registered
*/

bool CommandExecutor::requiresRegistration(Client& client, const std::string& command)
{
	// These commands are part of the registration process, do not require it
	if (command == "PASS" || command == "NICK" || command == "USER" || command == "PING")
		return false;
	
	// All other commands DO require full registration
	return !client.isRegistered();
}


/*
** sendWelcome() - Sends the welcome messages (welcome sequence)
** ------------------------------------------------------------
**
** Called when the client completes registration (PASS + NICK + USER).
** Sends the three mandatory numeric messages from RFC 2812:
**
** 001 RPL_WELCOME:   Main welcome message
** 002 RPL_YOURHOST:  Server information
** 003 RPL_CREATED:   Server creation date
**
** FORMAT (according to RFC 2812):
** --------------------------------
** :servername 001 <nick> :Welcome to the <networkname> Network <nick>!<user>@<host>
** :servername 002 <nick> :Your host is <servername>, running version <ver>
** :servername 003 <nick> :This server was created <date>
**
** After these messages, the client can start using commands
** like JOIN, PRIVMSG, etc.
*/

void CommandExecutor::sendWelcome(Client& client)
{
	// 001 RPL_WELCOME: Welcome message
	// Includes the client's "prefix" (nick!user@host) so they know their full identity
	sendReply(client, formatReply(RPL_WELCOME, client, ":Welcome to the IRC Network " + client.getPrefix()));
	
	// 002 RPL_YOURHOST: Server information and version
	sendReply(client, formatReply(RPL_YOURHOST, client, ":Your host is " + std::string(SERVER_NAME) + ", running version 1.0"));
	
	// 003 RPL_CREATED: Server creation date
	// In production, this should be the actual server start date
	sendReply(client, formatReply(RPL_CREATED, client, ":This server was created today"));
	
	// After this, the client is officially "connected" and can
	// use all available commands (JOIN, PRIVMSG, MODE, etc.)
}

/*
** ==========================================================================
** REGISTRATION / AUTHENTICATION COMMANDS
** ==========================================================================
*/

/*
** COMMAND: PASS - Authenticate with server password
** ────────────────────────────────────────────────────────────────────────
**
** Syntax: PASS <password>
**
** Must be the FIRST command sent by the client upon connecting.
** Validates the server password (protection against unauthorized access).
**
** IRC REGISTRATION ORDER:
** ──────────────────────
** 1. PASS <password>  ← This command
** 2. NICK <nickname>
** 3. USER <username> 0 * :<realname>
** → Client is registered (receives welcome 001, 002, 003)
**
** VALIDATIONS:
** ─────────────
** - Cannot be executed after registration
** - Must have exactly 1 parameter (the password)
** - The password must match the server's (_server->getPassword())
**
** RFC 2812 ERRORS:
** ────────────────
** 461 ERR_NEEDMOREPARAMS  PASS :Not enough parameters
** 462 ERR_ALREADYREGISTRED :You may not reregister
** 464 ERR_PASSWDMISMATCH  :Password incorrect
*/

void CommandExecutor::cmdPASS(Client& client, IRCMessage& msg)
{
	// Validación 1: ¿Ya está registrado?
	// No se puede cambiar el password después del registro
	if (client.isRegistered())
	{
		// ERR_ALREADYREGISTRED (462)
		sendReply(client, formatReply(ERR_ALREADYREGISTERED, client, ":You may not reregister"));
		return;
	}
	
	// Validación 2: ¿Tiene parámetro?
	if (msg.params.empty())
	{
		// ERR_NEEDMOREPARAMS (461)
		sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "PASS", ":Not enough parameters"));
		return;
	}

	// Validación 3: ¿El password es correcto?
	if (msg.params[0] == _server->getPassword())
	{
		// Password correcto: marcar como autenticado
		client.setHasPassword(true);
		std::cout << "Client " << client.getFd() << " authenticated successfully" << std::endl;
		
		// No enviamos respuesta si es correcto (comportamiento estándar IRC)
		// El cliente sabrá que funcionó cuando complete NICK y USER
	}
	else
	{
		// Password incorrecto
		// ERR_PASSWDMISMATCH (464)
		sendReply(client, formatReply(ERR_PASSWDMISMATCH, client, ":Password incorrect"));
		
		// En una implementación más estricta, podríamos desconectar al cliente
		// después de X intentos fallidos (para prevenir brute-force)
	}
	if (client.isRegistered())
		sendWelcome(client);
}

/*
** COMANDO: USER - Establecer username y realname
** ───────────────────────────────────────────────────────────────────────
**
** Sintaxis: USER <username> <hostname> <servername> :<realname>
**
** Completa el proceso de registro del cliente. Es el último de los
** tres comandos obligatorios (PASS, NICK, USER).
**
** PARÁMETROS:
** ───────────
** <username>:   Identificador del usuario (NO es el nickname)
** <hostname>:   Ignorado (el servidor usa la IP real del cliente)
** <servername>: Ignorado (legacy del protocolo IRC)
** <realname>:   Nombre "real" o descripción del usuario
**
** EJEMPLO:
** ────────
** USER pepe 0 * :Pepe García
**   username: "pepe"
**   realname: "Pepe García"
**
** El hostname y servername suelen enviarse como "0" y "*" (ignorados).
**
** VALIDACIONES:
** ─────────────
** - No se puede ejecutar después de estar registrado
** - Debe tener al menos 4 parámetros
**
** EFECTOS:
** ────────
** Si después de USER el cliente tiene PASS + NICK + USER:
** → isRegistered() = true
** → Enviar welcome messages (001, 002, 003)
**
** ERRORES RFC 2812:
** ────────────────
** 461 ERR_NEEDMOREPARAMS  USER :Not enough parameters
** 462 ERR_ALREADYREGISTRED :You may not reregister
*/

void CommandExecutor::cmdUSER(Client& client, IRCMessage& msg)
{
	// Validación 1: ¿Ya ejecutó USER anteriormente?
	if (client.hasUser())
	{
		// ERR_ALREADYREGISTRED (462)
		sendReply(client, formatReply(ERR_ALREADYREGISTERED, client, ":You may not reregister"));
		return;
	}
	
	// Validación 2: ¿Tiene los 4 parámetros requeridos?
	// USER <username> <hostname> <servername> :<realname>
	if (msg.params.size() < 3)
	{
		// ERR_NEEDMOREPARAMS (461)
		sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "USER", ":Not enough parameters"));
		return;
	}
	
	// Extraer y guardar username y realname
	client.setUsername(msg.params[0]);  // Primer parámetro: username
	client.setRealname(msg.trailing);  // Cuarto parámetro: realname (puede tener espacios)
	client.setHasUser(true);
	
	// Verificar si completó el registro
	// Necesita: hasPassword (PASS) + hasNick (NICK) + hasUser (USER)
	if (client.isRegistered())
	{
		// ¡Registro completado! Enviar mensajes de bienvenida
		sendWelcome(client);
		
		// A partir de aquí, el cliente puede usar todos los comandos
		// (JOIN, PRIVMSG, MODE, KICK, etc.)
	}
	// Si aún no completó el registro (falta PASS o NICK), no pasa nada
	// Simplemente esperamos a que envíe los comandos que faltan
}

void	CommandExecutor::cmdPING(Client& client, IRCMessage& msg)
{
	(void)client;
	(void)msg;
	sendReply(client, ":" + std::string(SERVER_NAME) + " PONG " + std::string(SERVER_NAME) + " :" + SERVER_NAME);
}

/*
** ==========================================================================
** COMANDOS DE CANALES
** ==========================================================================
*/

/*
** COMANDO: JOIN - Unirse a un canal
** ────────────────────────────────────────────────────────────────────────
**
** Sintaxis: JOIN <channel>
**
** Permite a un cliente unirse a un canal existente o crear uno nuevo
** si no existe.
**
** VALIDACIONES:
** ─────────────
** - El cliente debe estar registrado
** - Debe tener al menos 1 parámetro (nombre del canal)
** - El nombre del canal debe empezar por '#'
**
** COMPORTAMIENTO:
** ─────────────
** - Si el canal no existe, se crea
** - El primer usuario se convierte en operador
** - Se notifica al resto de usuarios del canal
**
** ERRORES RFC 2812:
** ────────────────
** 451 ERR_NOTREGISTERED    :You have not registered
** 461 ERR_NEEDMOREPARAMS  JOIN :Not enough parameters
** 403 ERR_NOSUCHCHANNEL   :No such channel
*/

void CommandExecutor::cmdJOIN(Client& client, IRCMessage& msg)
{
	// =========================
	// VALIDACIÓN 0: cliente registrado
	// =========================
	if (!client.isRegistered())
	{
		sendReply(client,
			formatReply(ERR_NOTREGISTERED, client, ":You have not registered"));
		return;
	}

	// =========================
	// VALIDACIÓN 1: tiene parámetro
	// =========================
	if (msg.params.empty())
	{
		sendReply(client,
			formatReply(ERR_NEEDMOREPARAMS, client, "JOIN", ":Not enough parameters"));
		return;
	}

	std::string channelName = msg.params[0];

	// =========================
	// VALIDACIÓN 2: nombre de canal válido
	// =========================
	if (channelName.empty() || channelName[0] != '#')
	{
		sendReply(client,
			formatReply(ERR_NOSUCHCHANNEL, client, channelName, ":No such channel"));
		return;
	}

	// =========================
	// UNIR O CREAR CANAL
	// =========================
	Channel* channel = _server->getChannel(channelName);
	bool isNewChannel = (channel == NULL);

	if (isNewChannel)
	{
		channel = _server->setChannel(channelName, client);
		if (msg.paramCount() > 1)
		{
			channel->setPassword(msg.params[1]);
		}
	}
	else
	{
		// Ya es miembro, no hacer nada
		if (channel->isMember(&client))
			return;

		// Verificar modo invite-only (+i)
		if (channel->isInviteOnly() && !channel->isInvited(&client))
		{
			sendReply(client, formatReply(ERR_INVITEONLYCHAN, client, channelName, ":Cannot join channel (+i)"));
			return;
		}

		// Verificar límite de usuarios (+l)
		if (channel->hasUserLimit() && channel->getMemberCount() >= channel->getUserLimit())
		{
			sendReply(client, formatReply(ERR_CHANNELISFULL, client, channelName, ":Cannot join channel (+l)"));
			return;
		}

		// Verificar password (+k)
		if (channel->hasPassword())
		{
			if (msg.params.size() < 2 || msg.params[1] != channel->getPassword())
			{
				sendReply(client, formatReply(ERR_BADCHANNELKEY, client, channelName, ":Cannot join channel (+k)"));
				return;
			}
		}

		// Canal existe → unir cliente
		if (!channel->addMember(&client))
		{
			sendReply(client,
				formatReply(ERR_BANNEDFROMCHAN, client, channelName, ":Cannot join channel"));
			return;
		}
	}

	// =========================
	// BROADCAST JOIN
	// =========================
	std::string joinMsg = ":" + client.getPrefix() + " JOIN " + channelName + "\r\n";
	channel->broadcast(joinMsg);

	// =========================
    // ENVIAR TOPIC (si existe)
    // =========================
    if (!channel->getTopic().empty())
    {
        sendReply(client, formatReply(RPL_TOPIC, client, channelName, ":" + channel->getTopic()));
    }

	// =========================
    // ENVIAR LISTA DE NOMBRES
    // =========================
    // RPL_NAMREPLY (353): = <channel> :<names>
    sendReply(client, ":" + std::string(SERVER_NAME) + " " + RPL_NAMREPLY + " " + 
              client.getNickname() + " = " + channelName + " :" + channel->getMemberList());

    // RPL_ENDOFNAMES (366): <channel> :End of /NAMES list
    sendReply(client, formatReply(RPL_ENDOFNAMES, client, channelName, ":End of /NAMES list"));
}



/*
** COMANDO: PRIVMSG - Envío de mensajes privados
** ────────────────────────────────────────────────────────────────────────
**
** Sintaxis: PRIVMSG <target> :<message>
**
** Envía un mensaje privado a un usuario o a un canal.
**
** VALIDACIONES:
** ─────────────
** - El cliente debe estar registrado
** - Debe tener un target
** - Debe tener un mensaje
** - El target debe existir
** - Si es canal, el cliente debe tener permiso para escribir
**
** ERRORES RFC 2812:
** ────────────────
** 411 ERR_NORECIPIENT       :No recipient given (PRIVMSG)
** 412 ERR_NOTEXTTOSEND     :No text to send
** 401 ERR_NOSUCHNICK       :No such nick/channel
** 403 ERR_NOSUCHCHANNEL   :No such channel
** 404 ERR_CANNOTSENDTOCHAN :Cannot send to channel
*/

void CommandExecutor::cmdPRIVMSG(Client& client, IRCMessage& msg)
{
	// Validation 1: Is the client already registered?
	// The password cannot be changed after registration
	if (msg.params.empty())
	{
		sendReply(client,
			formatReply(ERR_NORECIPIENT, client, ":No recipient given (PRIVMSG)"));
		return;
	// Validation 2: Does it have a parameter?
	}

	// Validación 2: ¿hay mensaje?
	if (msg.trailing.empty())
	{
		sendReply(client,
			formatReply(ERR_NOTEXTTOSEND, client, ":No text to send"));
		return;
	}

	std::string target = msg.params[0];
	std::string text = msg.trailing;

	// ======================
	// MESSAGE TO CHANNEL
	// ======================
	if (target[0] == '#')
	{
		Channel* channel = _server->getChannel(target);
		if (!channel)
		{
			sendReply(client,
				formatReply(ERR_NOSUCHCHANNEL, client, target, ":No such channel"));
			return;
		}

	// Check that the client is a member of the channel
		if (!channel->isMember(&client))
		{
			sendReply(client,
				formatReply(ERR_CANNOTSENDTOCHAN, client, target, ":Cannot send to channel"));
			return;
		}

	// Forward the message to all except the sender
	// Split the message into chunks < 512 bytes for IRC protocol
		std::string header = ":" + client.getPrefix() + " PRIVMSG " + target + " :";
		size_t maxChunkSize = 510 - header.length(); // 512 - 2 (\r\n) - header

		while (text.size() > maxChunkSize)
		{
			std::string	chunk = text.substr(0, maxChunkSize);
			text.erase(0, maxChunkSize);
			std::string message = header + chunk + "\r\n";
			channel->broadcast(message,	&client);
		}
		std::string message = header + text + "\r\n";
		channel->broadcast(message,	&client);
	}

	// ======================
	// MESSAGE TO USER
	// ======================
	else
	{
        if (target == "bot") {
            handleBotMessage(client, text, *_server);
            return;
        }

		Client* targetClient = _server->getClientByNick(target);
		if (!targetClient)
		{
			sendReply(client,
				formatReply(ERR_NOSUCHNICK, client, target, ":No such nick"));
			return;
		}

		std::string header = ":" + client.getPrefix() + " PRIVMSG " + target + " :";
		size_t maxChunkSize = 510 - header.length();

		while (text.size() > maxChunkSize)
		{
			std::string	chunk = text.substr(0, maxChunkSize);
			text.erase(0, maxChunkSize);
			targetClient->send(header + chunk + "\r\n");
		}
		targetClient->send(header + text + "\r\n");
	}
}

void CommandExecutor::cmdPART(Client& client, IRCMessage& msg)
{
	if (msg.params.empty()) {
		sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "PART", ":Not enough parameters"));
		return;
	}

	std::string channelName = msg.params[0];
	Channel* channel = _server->getChannel(channelName);

	if (!channel) {
		sendReply(client, formatReply(ERR_NOSUCHCHANNEL, client, channelName, ":No such channel"));
		return;
	}

	if (!channel->isMember(&client)) {
		sendReply(client, formatReply(ERR_NOTONCHANNEL, client, channelName, ":You're not on that channel"));
		return;
	}

	// Farewell message
	std::string partMsg = msg.trailing.empty() ? client.getNickname() : msg.trailing;
	std::string partNotify = ":" + client.getPrefix() + " PART " + channelName + " :" + partMsg;
	
	// Notify everyone (including the one leaving)
	channel->broadcast(partNotify);

	// Save if they were the only operator before removing
    bool wasOperator = channel->isOperator(&client);
    bool hadOtherOps = (channel->getOperatorCount() > 1);

	// Remove from channel
	channel->removeMember(&client);

	if (wasOperator && !hadOtherOps && !channel->isEmpty()) {
		Client* newOp = channel->promoteFirstMember();
		std::string modeNotify = ":" + std::string(SERVER_NAME) + " MODE " + channelName + " +o " + newOp->getNickname();
		channel->broadcast(modeNotify);
	}
}

/*
** ==========================================================================
** COMMAND: MODE - Change/query channel modes
** ==========================================================================
**
** Syntax: MODE <channel> [<modestring> [<mode arguments>...]]
**
** Without modestring: Queries the current channel modes
** With modestring: Modifies the channel modes
**
** SUPPORTED MODES (see subject):
** ──────────────────────────────
** +i/-i : Invite-only - Only invited users can join
** +t/-t : Topic restricted - Only ops can change topic
** +k/-k : Key/password - Requires password to join
** +o/-o : Operator - Grants/removes operator privileges to user
** +l/-l : Limit - Sets user limit
**
** EXAMPLES:
** ─────────
** MODE #channel              → Query current modes
** MODE #channel +i           → Enable invite-only
** MODE #channel -i           → Disable invite-only
** MODE #channel +k secret    → Set password "secret"
** MODE #channel -k           → Remove password
** MODE #channel +o nick      → Grant operator to nick
** MODE #channel -o nick      → Remove operator from nick
** MODE #channel +l 50        → Set user limit to 50
** MODE #channel -l           → Remove user limit
** MODE #channel +it          → Enable invite-only AND topic restricted
**
** RFC 2812 ERRORS:
** ────────────────
** 403 ERR_NOSUCHCHANNEL    :No such channel
** 441 ERR_USERNOTINCHANNEL :They aren't on that channel
** 442 ERR_NOTONCHANNEL     :You're not on that channel
** 461 ERR_NEEDMOREPARAMS   :Not enough parameters
** 467 ERR_KEYSET           :Channel key already set (optional)
** 472 ERR_UNKNOWNMODE      :is unknown mode char to me (optional)
** 482 ERR_CHANOPRIVSNEEDED :You're not channel operator
*/

void CommandExecutor::cmdMODE(Client& client, IRCMessage& msg) {
	// Validation 1: Does it have parameters?
	if (msg.params.empty()) {
		sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "MODE", ":Not enough parameters"));
		return;
	}

	std::string channelName = msg.params[0];

	// Validation 2: Is it a valid channel? (starts with # or &)
	if (channelName[0] != '#' && channelName[0] != '&')
		return;

	// Validation 3: Does the channel exist?
	Channel* channel = _server->getChannel(channelName);
	if (!channel) {
		sendReply(client, formatReply(ERR_NOSUCHCHANNEL, client, channelName, ":No such channel"));
		return;
	}

	// CASE A: Only mode query (no modestring)
	if (msg.params.size() == 1) {
		// RPL_CHANNELMODEIS (324): <channel> <mode> <mode params>
        std::string modes = channel->getModeString();
        std::string modeParams = "";

		// Add visible parameters (limit, NO password for security)
        if (channel->hasUserLimit()) {
            std::ostringstream oss;
            oss << channel->getUserLimit();
            modeParams += " " + oss.str();
        }

        sendReply(client, formatReply(RPL_CHANNELMODEIS, client, channelName, modes + modeParams));
        return;
    }

	// CASE B: Modify modes - Only operators can
	// Validation 4: Is the client in the channel?
    if (!channel->isMember(&client)) {
        sendReply(client, formatReply(ERR_NOTONCHANNEL, client, channelName, ":You're not on that channel"));
        return;
    }

	// Validation 5: Is the client a channel operator?
    if (!channel->isOperator(&client)) {
        sendReply(client, formatReply(ERR_CHANOPRIVSNEEDED, client, channelName, ":You're not channel operator"));
        return;
    }

	// Parse the modestring
	std::string modestring = msg.params[1];
	size_t paramIndex = 2;  // Index for mode arguments that require them

    bool adding = true;  // true = '+', false = '-'
    std::string appliedModes = "";
    std::string appliedParams = "";
	std::string newOpNotify = "";
	bool new_operator = false;

	if (modestring[0] == '+')
		;
	else if (modestring[0] == '-')
		;
	else
		return;
    for (size_t i = 0; i < modestring.length(); i++) {
        char mode = modestring[i];

        if (mode == '+') {
            adding = true;
            continue;
        }
        else if (mode == '-') {
            adding = false;
            continue;
        }

        switch (mode) {
            case 'i':  // Invite-only
                channel->setInviteOnly(adding);
                appliedModes += (adding ? "+i" : "-i");
                break;

            case 't':  // Topic restricted
                channel->setTopicRestricted(adding);
                appliedModes += (adding ? "+t" : "-t");
                break;

            case 'k':  // Key/password
				if (adding) {
					// +k requires a parameter (the password)
                    if (paramIndex >= msg.params.size()) {
                        sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "MODE", ":Not enough parameters"));
                        continue;
                    }
                    std::string key = msg.params[paramIndex++];
                    channel->setPassword(key);
                    appliedModes += "+k";
                    appliedParams += " " + key;
                }
                else {
					// -k removes the password
                    channel->setPassword("");
                    appliedModes += "-k";
                }
                break;

            case 'o':  // Operator
            {
				// +o/-o requires a parameter (the nickname)
                if (paramIndex >= msg.params.size()) {
                    sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "MODE", ":Not enough parameters"));
                    continue;
                }
                std::string targetNick = msg.params[paramIndex++];
                Client* target = channel->findMemberByNick(targetNick);
                
                if (!target) {
                    sendReply(client, formatReply(ERR_USERNOTINCHANNEL, client, targetNick + " " + channelName, ":They aren't on that channel"));
                    continue;
                }

                if (adding)
                    channel->addOperator(target);
                else
				{
                    channel->removeOperator(target);
					if (channel->getOperatorCount() == 0)
					{
						new_operator = true;
						Client* newOp = channel->promoteFirstMember();
						newOpNotify = ":" + std::string(SERVER_NAME) + " MODE " + channelName + " +o " + newOp->getNickname();
					}
				}
                appliedModes += (adding ? "+o" : "-o");
                appliedParams += " " + targetNick;
                break;
            }

            case 'l':  // User limit
                if (adding) {
					// +l requires a parameter (the limit)
                    if (paramIndex >= msg.params.size()) {
                        sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "MODE", ":Not enough parameters"));
                        continue;
                    }
                    std::string limitStr = msg.params[paramIndex++];

					bool isValidNumber = !limitStr.empty();
					for (size_t i = 0; i < limitStr.size() && isValidNumber; ++i)
						if (!std::isdigit(limitStr[i]))
							isValidNumber = false;
					if (!isValidNumber) {
						sendReply(client, ":" + std::string(SERVER_NAME) + " 696 " + client.getNickname() + " " + channelName + " l " + limitStr + " :Invalid limit value, must be a positive integer");
						continue;
					}
                    int limit = std::atoi(limitStr.c_str());
                    if (limit > 0) {
                        channel->setUserLimit(static_cast<size_t>(limit));
                        appliedModes += "+l";
                        appliedParams += " " + limitStr;
                    }
					else
						sendReply(client, ":" + std::string(SERVER_NAME) + " 696 " + client.getNickname() + " " + channelName + " l " + limitStr + " :Invalid limit value, must be a positive integer");
                }
				else {
					// -l removes the limit
                    channel->setUserLimit(0);
                    appliedModes += "-l";
                }
                break;

            default:
				sendReply(client, formatReply(ERR_UNKNOWNMODE, client, "MODE", ":is unknown mode char to me"));
                break;
        }
    }

	// If modes were applied, notify everyone in the channel
    if (!appliedModes.empty()) {
        std::string modeNotify = ":" + client.getPrefix() + " MODE " + channelName + " " + appliedModes + appliedParams;
        channel->broadcast(modeNotify);
		if (new_operator)
			channel->broadcast(newOpNotify);
    }
}

/*
** COMMAND: KICK - Remove a user from a channel
** ────────────────────────────────────────────────────────────────────────
**
** Syntax: KICK <channel> <user> [:<reason>]
**
** Allows a channel operator to remove another user from the channel.
**
** VALIDATIONS:
** ─────────────
** - Must have at least 2 parameters (channel and user)
** - The channel must exist
** - The executing client must be in the channel
** - The client must be a channel operator
** - The user to be removed must be in the channel
**
** BEHAVIOR:
** ──────────────
** - Notifies all users in the channel (broadcast)
** - Removes the user from the channel
** - Optionally includes the reason for removal
**
** RFC 2812 ERRORS:
** ────────────────
** 461 ERR_NEEDMOREPARAMS        KICK :Not enough parameters
** 403 ERR_NOSUCHCHANNEL   <channel> :No such channel
** 442 ERR_NOTONCHANNEL    <channel> :You're not on that channel
** 482 ERR_CHANOPRIVSNEEDED       :You must have channel operator status
** 441 ERR_USERNOTINCHANNEL <user> :They aren't on that channel
*/

void CommandExecutor::cmdKICK(Client& client, IRCMessage& msg)
{
	// =========================
	// VALIDATION 0: parameters
	// =========================
	if (msg.paramCount() < 2)
	{
		sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "KICK", ":Not enough parameters"));
		return ;
	}

	// =========================
	// VALIDATION 1: channel exists
	// =========================
	Channel*	channel = _server->getChannel(msg.params[0]);
	if (!channel)
	{
		sendReply(client, formatReply(ERR_NOSUCHCHANNEL, client, msg.params[0], ":No such channel"));
		return ;
	}

	// =========================
	// VALIDATION 2: client is in channel
	// =========================
	if (!channel->isMember(&client))
	{
		sendReply(client, formatReply(ERR_NOTONCHANNEL, client, msg.params[0], ":You're not on that channel"));
		return;
	}

	// =========================
	// VALIDATION 3: client is channel operator
	// =========================
	if (!channel->isOperator(&client))
	{
		sendReply(client, formatReply(ERR_CHANOPRIVSNEEDED, client, ":You must have channel operator status to do that"));
		return;
	}

	if (msg.trailing.size() > 100)
	{
		sendReply(client, formatReply(ERR_REASONTOOLONG, client, ":Reason message too long. 100 chars max."));
		return;
	}

	// =========================
	// VALIDATION 4: target exists and is in channel
	// =========================
	Client* target = _server->getClientByNick(msg.params[1]);
	if (!target || !channel->isMember(target))
	{
	    sendReply(client, formatReply(ERR_USERNOTINCHANNEL, client, msg.params[1], ":They aren't on that channel"));
	    return;
	}

	// =========================
	// KICK MESSAGE CONSTRUCTION
	// =========================
	// Format: :nick!user@host KICK #channel target [:reason]
	std::string kickMsg = ":" + client.getPrefix() + " KICK " + channel->getName() + " " + target->getNickname();

	// Add reason if present
	if (!msg.trailing.empty())
	    kickMsg += " :" +  msg.trailing;

	kickMsg += "\r\n";

	// =========================
	// BROADCAST TO ALL IN CHANNEL
	// =========================
	channel->broadcast(kickMsg);

	// Save if they were the only operator before removing
    bool wasOperator = channel->isOperator(target);
    bool hadOtherOps = (channel->getOperatorCount() > 1);

	// =========================
	// REMOVE FROM CHANNEL
	// =========================
	channel->removeMember(target);

	if (wasOperator && !hadOtherOps && !channel->isEmpty()) {
		Client* newOp = channel->promoteFirstMember();
		std::string modeNotify = ":" + std::string(SERVER_NAME) + " MODE " + msg.params[0] + " +o " + newOp->getNickname();
		channel->broadcast(modeNotify);
	}
}

/*
** COMMAND: TOPIC - Set or query channel topic
** ==========================================================================
**
** Syntax: TOPIC <channel> [<topic>]
**
** Allows a client to set or query the topic of a channel.
**
** VALIDATIONS:
** - Must specify a channel
** - Channel must exist
** - Client must be a member of the channel
** - If setting topic, must be operator if +t is set
** - Topic length limited (100 chars)
**
** BEHAVIOR:
** - If no topic parameter, returns the current topic
** - If topic is set, updates and broadcasts to channel
**
** ERRORS:
** 461 ERR_NEEDMOREPARAMS  TOPIC :Not enough parameters
** 403 ERR_NOSUCHCHANNEL   :No such channel
** 442 ERR_NOTONCHANNEL    :You're not on that channel
** 482 ERR_CHANOPRIVSNEEDED: You're not channel operator
** 332 RPL_TOPIC           :Current topic
** 331 RPL_NOTOPIC         :No topic is set
*/
void CommandExecutor::cmdTOPIC(Client& client, IRCMessage& msg)
{
   if (msg.params.empty())
   {
	   sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "TOPIC", ":Not enough parameters"));
	   return;
   }
   Channel*   channel = _server->getChannel(msg.params[0]);
   if (!channel)
   {
	   sendReply(client, formatReply(ERR_NOSUCHCHANNEL, client, msg.params[0], ":No such channel"));
	   return;
   }
   if (!channel->isMember(&client))
   {
	   sendReply(client, formatReply(ERR_NOTONCHANNEL, client, msg.params[0], ":You're not on that channel"));
	   return;
   }
   if (msg.trailing.empty())
   {
	   if (channel->getTopic().empty())
	   {
		   sendReply(client, formatReply(RPL_NOTOPIC, client, msg.params[0], ":No topic is set"));
		   return;
	   }
	   sendReply(client, formatReply(RPL_TOPIC, client, msg.params[0], ":" + channel->getTopic()));
	   return;
   }
   if (channel->isTopicRestricted() && !channel->isOperator(&client))
   {
	   sendReply(client, formatReply(ERR_CHANOPRIVSNEEDED, client, ":You must have channel operator status to do that"));
	   return;
   }

   if (msg.trailing.size() > 100)
   {
	   sendReply(client, formatReply(ERR_TOPICTOOLONG, client, ":100 chars TOPIC limit"));
	   return;
   }

   channel->setTopic(msg.trailing);
   std::string   topicMsg = ":" + client.getPrefix() + " TOPIC " + channel->getName() + " :" + msg.trailing + "\r\n";
   channel->broadcast(topicMsg);
}

/*
** COMMAND: INVITE - Invite a user to a channel
** ==========================================================================
**
** Syntax: INVITE <nick> <channel>
**
** Allows a client to invite another user to a channel. If the channel is invite-only (+i), only operators can invite.
**
** VALIDATIONS:
** - Must specify a target nick and channel
** - Channel must exist
** - Target user must exist
** - Client must be a member of the channel
** - Target must not already be in the channel
** - If invite-only, client must be operator
**
** BEHAVIOR:
** - Adds the target to the invite list
** - Notifies both the inviter and the invited user
**
** ERRORS:
** 461 ERR_NEEDMOREPARAMS  INVITE :Not enough parameters
** 403 ERR_NOSUCHCHANNEL   :No such channel
** 401 ERR_NOSUCHNICK      :No such nick
** 442 ERR_NOTONCHANNEL    :You're not on that channel
** 443 ERR_USERONCHANNEL   :is already on channel
** 482 ERR_CHANOPRIVSNEEDED: You're not channel operator
** 341 RPL_INVITING        :Invitation sent
*/
void   CommandExecutor::cmdINVITE(Client& client, IRCMessage& msg)
{
   if (msg.paramCount() < 2)
   {
	   sendReply(client, formatReply(ERR_NEEDMOREPARAMS, client, "INVITE", ":Not enough parameters"));
	   return;
   }
   Channel*   channel = _server->getChannel(msg.params[1]);
   if (!channel)
   {
	   sendReply(client, formatReply(ERR_NOSUCHCHANNEL, client, msg.params[1], ":No such channel"));
	   return;
   }
   Client* target = _server->getClientByNick(msg.params[0]);
   if (!target)
   {
	   sendReply(client, formatReply(ERR_NOSUCHNICK, client, msg.params[0], ":No such nick"));
	   return;
   }
   if (!channel->isMember(&client))
   {
	   sendReply(client, formatReply(ERR_NOTONCHANNEL, client, msg.params[1], ":You're not on that channel"));
	   return;
   }
   if (channel->isMember(target))
   {
	   sendReply(client, formatReply(ERR_USERONCHANNEL, client, msg.params[0] + " " + msg.params[1], ":is already on channel"));
	   return ;
   }
   if (channel->isInviteOnly() && !channel->isOperator(&client))
   {
	   sendReply(client, formatReply(ERR_CHANOPRIVSNEEDED, client, msg.params[1], ":You're not channel operator"));
	   return;
   }
   channel->addInvite(target);
   sendReply(client, ":" + std::string(SERVER_NAME) + " " + RPL_INVITING + " " + 
			  client.getNickname() + " " + msg.params[0] + " " + msg.params[1]);
   sendReply(*target, ":" + client.getPrefix() + " INVITE " + msg.params[0] + " :" + msg.params[1]);
}

/*
** COMMAND: QUIT - Disconnect from the server
** ==========================================================================
**
** Syntax: QUIT [<message>]
**
** Allows a client to disconnect from the server. Removes the client from all channels and closes the connection.
**
** BEHAVIOR:
** - Removes the client from all channels
** - Disconnects the client socket
*/
void   CommandExecutor::cmdQUIT(Client& client, IRCMessage& msg)
{
	(void)msg;
	int fd = client.getFd();
	_server->removeClientFromAllChannels(&client);
	_server->disconnectClient(fd);
}


/*
** COMMAND: WHO - List users (not implemented)
** ==========================================================================
**
** Syntax: WHO [<name>]
**
** Would list users matching a mask or in a channel. Not implemented in this server.
*/
void   CommandExecutor::cmdWHO(Client& client, IRCMessage& msg)
{
	(void)client;
	(void)msg;
}
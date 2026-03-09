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

#pragma once

#include <map>
#include <string>
#include "Client.hpp"
#include "Parser.hpp"
#include "irc.hpp"

class Server;  // Forward declaration to avoid circular dependencies

/*
** ==========================================================================
** COMMAND EXECUTOR - IRC Command Dispatcher
** ==========================================================================
**
** This class acts as a DISPATCHER for IRC commands.
** It receives a parsed message (IRCMessage) and executes the appropriate command.
**
** ARCHITECTURE:
** -------------
** ┌──────────────────┐
** │ handleClientMsg  │ (reads from socket)
** └────────┬─────────┘
**          │ appendToBuffer() + extractCommand()
**          ▼
** ┌──────────────────┐
** │  Parser::parse() │ (parses the message)
** └────────┬─────────┘
**          │ IRCMessage
**          ▼
** ┌──────────────────┐
** │ Executor::execute│ (looks up command in the map)
** └────────┬─────────┘
**          │
**          ├─→ cmdPASS()    (authentication)
**          ├─→ cmdNICK()    (set nickname)
**          ├─→ cmdUSER()    (complete registration)
**          ├─→ cmdJOIN()    (join channel)
**          ├─→ cmdPRIVMSG() (send message)
**          └─→ cmdPING()    (respond to PONG)
**
** COMMAND PATTERN:
** ---------------
** Uses a std::map to associate command names (strings) with
** member function pointers. This allows adding new commands
** easily without modifying the execute() method.
**
** IRC REGISTRATION FLOW:
** ----------------------
** 1. Client connects → not authenticated
** 2. PASS <password>  → hasPassword = true
** 3. NICK <nickname>  → hasNick = true
** 4. USER <user> ...  → hasUser = true
** → isRegistered() = true → Send welcome (001, 002, 003)
*/

class	CommandExecutor
{
	private:
		// === COMMAND TABLE (COMMAND PATTERN) ===
		// Pointer to member function: allows calling methods dynamically
		// Instead of a huge switch-case, we use a map to associate
		// the command name with its corresponding handler function
		typedef void (CommandExecutor::*CommandHandler)(Client&, IRCMessage&);
		Server*										_server;  // Reference to the server (access to clients, channels, password...)
		std::map<std::string, CommandHandler> 		_commandMap;
		
	
		// === IRC COMMAND HANDLERS ===
		// Each command has its own private method
		// They are executed through the _commandMap
		
		// --- Registration / authentication commands ---
		void			cmdPASS(Client& client, IRCMessage& msg);		// Authenticate with password
		void			cmdNICK(Client& client, IRCMessage& msg);		// Set/change nickname
		void			cmdUSER(Client& client, IRCMessage& msg);		// Complete registration (username + realname)
		
		// --- Channel commands ---
		void			cmdJOIN(Client& client, IRCMessage& msg);		// Join a channel
		void			cmdPRIVMSG(Client& client, IRCMessage& msg);	// Send message (channel or private)
		void			cmdPART(Client& client, IRCMessage& msg);		// Leave a channel
		void			cmdTOPIC(Client& client, IRCMessage& msg);		// Change/view topic
		
		// --- Operator commands ---
		void			cmdINVITE(Client& client, IRCMessage& msg);		// Invite to channel
		void			cmdKICK(Client& client, IRCMessage& msg);		// Kick user
		void			cmdMODE(Client& client, IRCMessage& msg);		// Change channel modes

		// --- General commands ---
		void			cmdPING(Client& client, IRCMessage& msg);		// Keep-alive
		void			cmdQUIT(Client& client, IRCMessage& msg);		// Clean disconnect
		void			cmdWHO(Client& client, IRCMessage& msg);		// Empty command, not required. Only used to clean HexChat output.

		// === HELPER METHODS ===
		
		// Sends a formatted reply to the client (adds \r\n automatically)
		void			sendReply(Client& client, const std::string& reply);
		// Reply formatting using standard numeric codes
		std::string		formatReply(const std::string& code, Client& client, const std::string& message);
		std::string		formatReply(const std::string& code, Client& client, const std::string& param, const std::string& message);

		// Checks whether a command requires the client to be registered
		// PASS, NICK, USER, PING do not require registration (part of the process)
		// All other commands DO require full registration
		bool			requiresRegistration(Client& client, const std::string& command);
		
		// Sends welcome messages (RPL_WELCOME, RPL_YOURHOST, RPL_CREATED)
		// Called when the client completes PASS + NICK + USER
		void			sendWelcome(Client& client);
	
	public:
		// === CONSTRUCTOR ===
		// Initializes the command map, registering all handlers
		CommandExecutor(Server* server);
		
		// === MAIN METHOD ===
		// Executes a parsed IRC command:
		// 1. Looks up the command in the map
		// 2. Checks whether registration is required
		// 3. Calls the corresponding handler
		void			execute(Client& client, IRCMessage& msg);
};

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

#include "Client.hpp"
#include <string>

#define BOTNAME "bot"

/*
** ==========================================================================
** BOT UTILITIES - IRC Bot helper functions
** ==========================================================================
**
** Provides functions for initializing and interacting with the IRC bot.
**
** - initBot(Client&): Initializes the bot client with default values
** - getTime(): Returns the current server time as a string
** - handleBotMessage(): Handles messages directed to the bot
*/

// Initializes the bot client with default values (nickname, username, etc.)
void initBot(Client &bot);

// Returns the current time as a string (format: YYYY-MM-DD HH:MM:SS)
std::string getTime();

class Server; // Forward declaration

// Handles messages sent to the bot from a client
void handleBotMessage(Client& sender, const std::string& text, const Server& server);

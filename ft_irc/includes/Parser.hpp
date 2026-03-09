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

#include <string>
#include <vector>
#include <iostream>

/*
** ==========================================================================
** IRC PARSER - IRC protocol message analyzer
** ==========================================================================
**
** Format of an IRC message (according to RFC 1459/2812):
** ------------------------------------------------------
**
** [:prefix] <command> [param1] [param2] ... [:trailing]
**
** Where:
** - prefix:   (Optional) Message origin. Starts with ':'
**             Example: ":nick!user@host"
** - command:  The IRC command (NICK, JOIN, PRIVMSG, etc.)
** - params:   Command parameters separated by spaces
** - trailing: (Optional) Last parameter, can contain spaces.
**             Starts with ':' in the parameter position.
**
** EXAMPLES:
** ---------
** "NICK pepe"
**   → command: NICK, params: ["pepe"]
**
** "PRIVMSG #general :Hello everyone!"
**   → command: PRIVMSG, params: ["#general", "Hello everyone!"]
**
** ":pepe!user@host PRIVMSG #42 :Message with spaces"
**   → prefix: "pepe!user@host", command: PRIVMSG,
**     params: ["#42", "Message with spaces"]
**
** "JOIN #channel1,#channel2"
**   → command: JOIN, params: ["#channel1,#channel2"]
**
** "USER username 0 * :Real Name"
**   → command: USER, params: ["username", "0", "*", "Real Name"]
**
** "JOIN #canal1,#canal2"
**   → command: JOIN, params: ["#canal1,#canal2"]
**
** "USER username 0 * :Real Name"
**   → command: USER, params: ["username", "0", "*", "Real Name"]
**
*/

/*
** Structure representing a parsed IRC message
*/
struct IRCMessage
{
	std::string              prefix;    // Message origin (without the leading ':')
	std::string              command;   // Command (NICK, JOIN, PRIVMSG, etc.)
	std::vector<std::string> params;    // List of parameters
	std::string              trailing;  // Message body

	// Default constructor
	IRCMessage();
	// Clears all fields
	void clear();
	// Checks whether the message is empty (no command)
	bool empty() const;
	// Returns the number of parameters
	size_t paramCount() const;
	// Safe access to parameters (returns "" if out of range)
	const std::string& getParam(size_t index) const;
	// Prints the parsed message contents
	void printParsedMessage();
};

/*
** ==========================================================================
** PARSER CLASS - Static IRC message parser
** ==========================================================================
**
** Utility class with static methods to parse IRC messages.
** No instantiation required; all methods are static.
**
** USAGE:
** ------
** std::string raw = "PRIVMSG #channel :Hello world";
** IRCMessage msg = Parser::parse(raw);
**
** // Access the components:
** msg.command   → "PRIVMSG"
** msg.params[0] → "#channel"
** msg.params[1] → "Hello world"
*/

class Parser
{
	private:
		// Private constructor - this class must not be instantiated
		Parser();
		~Parser();

	public:
		// === MAIN METHOD ===

		// Parses a raw IRC message and returns an IRCMessage structure
		// The message must NOT include the trailing \r\n (use Client::extractCommand())
		static IRCMessage parse(const std::string& rawMessage);

		// === HELPER METHODS ===

		// Converts a string to uppercase (for IRC commands)
		static std::string toUpper(const std::string& str);

		// Trims leading and trailing spaces from a string
		static std::string trim(const std::string& str);

		// Splits a string using a delimiter
		static std::vector<std::string> split(const std::string& str, char delimiter);

		// Checks whether a nickname is valid according to IRC rules
		static bool isValidNickname(const std::string& nickname);

		// Checks whether a channel name is valid
		static bool isValidChannelName(const std::string& channelName);
};

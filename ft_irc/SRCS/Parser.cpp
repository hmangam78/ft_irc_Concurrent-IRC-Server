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

#include "../includes/Parser.hpp"
#include <cctype>
#include <algorithm>

/*
** ==========================================================================
** IRCMessage METHODS
** ==========================================================================
*/

IRCMessage::IRCMessage() : prefix(""), command(""), trailing("")
{}

void IRCMessage::clear() {
    prefix.clear();
    command.clear();
    params.clear();
    trailing.clear();
}

bool IRCMessage::empty() const {
    return command.empty();
}

// Returns the number of parameters
size_t IRCMessage::paramCount() const {
    return params.size();
}

// Safe parameter access (returns "" if it does not exist)
const std::string& IRCMessage::getParam(size_t index) const {
    static const std::string empty = "";
    if (index < params.size())
        return params[index];
    return empty;
}

// Prints the contents of the parsed message
void IRCMessage::printParsedMessage() {
    std::cout << "Prefix: " << prefix << std::endl;
    std::cout << "Command: " << command << std::endl;
    std::cout << "Params: [";
    for (size_t i = 0; i < params.size(); i++) {
        std::cout << params[i];
        if (i + 1 < params.size())
            std::cout << ", ";
    }
    std::cout << "]" << std::endl;
    std::cout << "Trailing: " << trailing << std::endl;
}

/*
** ==========================================================================
** MAIN METHOD: parse()
** ==========================================================================
**
** Parses a raw IRC message following the RFC 1459/2812 format:
** [:prefix] <command> [param1] [param2] ... [:trailing]
**
** ALGORITHM:
** ----------
** 1. If it starts with ':', extract the prefix (up to the first space)
** 2. Extract the command (next token, converted to uppercase)
** 3. Extract parameters:
**    - If a parameter starts with ':', everything after is ONE parameter
**    - Otherwise, it's an individual parameter (up to the next space)
**
** STEP-BY-STEP EXAMPLE:
** ---------------------
** Input: ":nick!user@host PRIVMSG #channel :Message to parse!"
**
** Step 1: Detect prefix → "nick!user@host"
**         Rest: "PRIVMSG #channel :Message to parse!"
**
** Step 2: Extract command → "PRIVMSG"
**         Rest: "#channel :Message to parse!"
**
** Step 3: Extract param1 → "#channel"
**         Rest: ":Message to parse!"
**
** Step 4: Detect ':' → trailing → "Message to parse!"
**
** Result:
**   prefix  = "nick!user@host"
**   command = "PRIVMSG"
**   params  = ["#canal", "Hasta la p**** de parsear!"]
*/

IRCMessage Parser::parse(const std::string& rawMessage) {

    IRCMessage result;

    // Empty message = nothing to parse
    if (rawMessage.empty())
        return result;

    std::string msg = trim(rawMessage);
    if (msg.empty())
        return result;

    size_t pos = 0;

    // ─────────────────────────────────────────────────────────────────────
    // STEP 1: Extract PREFIX (if it exists)
    // ─────────────────────────────────────────────────────────────────────
    // If the message starts with ':', what follows up to the first space
    // is the prefix (origin of the message)
    if (msg[0] == ':') {
        size_t spacePos = msg.find(' ', 1);
        if (spacePos == std::string::npos)
            return result; // Only prefix, no command - invalid message

        result.prefix = msg.substr(1, spacePos - 1); // Store the prefix WITHOUT the initial ':'
        pos = spacePos + 1;

        while (pos < msg.length() && msg[pos] == ' ') // Skip extra spaces between prefix and command
            pos++;
    }

    // ─────────────────────────────────────────────────────────────────────
    // STEP 2: Extract COMMAND
    // ─────────────────────────────────────────────────────────────────────
    // The command is the next token (up to the next space)
    // We convert it to uppercase for easy comparisons
    if (pos >= msg.length())
        return result;  // No command

    size_t cmdEnd = msg.find(' ', pos);
    if (cmdEnd == std::string::npos) { // The command is everything left (no parameters)
        result.command = toUpper(msg.substr(pos));
        return result;
    }

    result.command = toUpper(msg.substr(pos, cmdEnd - pos));
    pos = cmdEnd + 1;

    while (pos < msg.length() && msg[pos] == ' ') // Skip extra spaces between command and parameters
        pos++;

    // ─────────────────────────────────────────────────────────────────────
    // STEP 3: Extract PARAMETERS
    // ─────────────────────────────────────────────────────────────────────
    // Parameters are separated by spaces.
    // EXCEPT: If a parameter starts with ':', everything after
    // (including spaces) is a SINGLE parameter (trailing, the message body).
    //
    // This allows messages like: PRIVMSG #channel :Message to parse!
    // "Message to parse!" is a single parameter.
    while (pos < msg.length()) {

        if (msg[pos] == ':') { // Is it a trailing? (parameter with spaces)
            result.trailing = msg.substr(pos + 1); // Everything left (without the ':') is the trailing
            break;  // No more parameters after the trailing
        }

        size_t paramEnd = msg.find(' ', pos); // Normal parameter: up to the next space
        if (paramEnd == std::string::npos) { // It's the last parameter
            result.params.push_back(msg.substr(pos));
            break;
        }

        result.params.push_back(msg.substr(pos, paramEnd - pos)); // Extract this parameter and continue
        pos = paramEnd + 1;

        while (pos < msg.length() && msg[pos] == ' ') // Skip extra spaces between parameters
            pos++;
    }

    return result;
}

/*
** ==========================================================================
** AUXILIARY METHODS
** ==========================================================================
*/

/*
** toUpper() - Converts a string to uppercase
** ─────────────────────────────────────────────
** IRC commands are case-insensitive, so we convert them
** to uppercase for uniform comparisons.
** 
** "nick" → "NICK"
** "Privmsg" → "PRIVMSG"
*/
std::string Parser::toUpper(const std::string& str) {
    std::string result = str;
    for (size_t i = 0; i < result.length(); i++)
        result[i] = std::toupper(static_cast<unsigned char>(result[i]));
    return result;
}

/*
** trim() - Elimina espacios al inicio y final
** ────────────────────────────────────────────
** Limpia el mensaje de espacios innecesarios antes de parsearlo.
** 
** "  NICK pepe  " → "NICK pepe"
*/
std::string Parser::trim(const std::string& str) {
    if (str.empty())
        return str;

    size_t start = 0;
    size_t end = str.length();

    while (start < end && std::isspace(static_cast<unsigned char>(str[start])))
        start++;

    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1])))
        end--;

    return str.substr(start, end - start);
}

/*
** split() - Splits a string by a delimiter
*/
std::vector<std::string> Parser::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;

    if (str.empty())
        return tokens;

    size_t start = 0;
    size_t end = str.find(delimiter);

    while (end != std::string::npos) {
        std::string token = str.substr(start, end - start);
        if (!token.empty())  // Ignore empty tokens
            tokens.push_back(token);
        start = end + 1;
        end = str.find(delimiter, start);
    }

    std::string lastToken = str.substr(start); // Add the last token
    if (!lastToken.empty())
        tokens.push_back(lastToken);

    return tokens;
}

/*
** isValidNickname() - Checks if a nickname follows IRC rules
** ──────────────────────────────────────────────────────────────────
**
** According to RFC 2812:
** - Length: 1-9 characters (though many servers allow more)
** - First character: letter (a-z, A-Z) or special character ([\]^_`{|})
** - Following: letters, digits, '-', or special characters
** - CANNOT start with a digit or contain spaces
**
** IRC special characters: [ \ ] ^ _ ` { | }
** (These are ASCII characters 91-96 and 123-125)
*/
bool Parser::isValidNickname(const std::string& nickname) {
    if (nickname.empty() || nickname.length() > 9)
        return false;

    const std::string specialChars = "[]\\^_`{|}";

    char first = nickname[0];
    bool validFirst = std::isalpha(static_cast<unsigned char>(first)) ||
                      (specialChars.find(first) != std::string::npos);

    if (!validFirst)
        return false;

    for (size_t i = 1; i < nickname.length(); i++) {
        char c = nickname[i];
        bool validChar = std::isalnum(static_cast<unsigned char>(c)) ||
                         c == '-' ||
                         (specialChars.find(c) != std::string::npos);

        if (!validChar)
            return false;
    }

    return true;
}

/*
** isValidChannelName() - Checks if a channel name is valid
** ────────────────────────────────────────────────────────────────
**
** According to RFC 2812:
** - Must start with '#' (normal channels) or '&' (local channels)
** - Cannot contain spaces, commas (,), or NUL character (\0)
** - Cannot contain the bell character (ASCII 7)
** - Maximum length: 50 characters (including the prefix)
*/
bool Parser::isValidChannelName(const std::string& channelName) {
    if (channelName.length() < 2 || channelName.length() > 50)
        return false;

    if (channelName[0] != '#' && channelName[0] != '&')
        return false;

    for (size_t i = 1; i < channelName.length(); i++)
        if (channelName[i] == ' '
            || channelName[i] == ','
            || channelName[i] == '\0'
            || channelName[i] == '\x07')
            return false;

    return true;
}

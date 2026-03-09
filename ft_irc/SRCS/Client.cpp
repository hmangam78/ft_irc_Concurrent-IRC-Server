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

#include <cerrno>
#include "../includes/Client.hpp"

// Default constructor - required for std::map
// std::map requires the Value type to be default-constructible
Client::Client()
    : _fd(-1)
    , _ip("")
    , _recvBuffer("")
    , _nickname("")
    , _username("")
    , _realname("")
    , _hasPassword(false)
    , _hasNick(false)
    , _hasUser(false)
    , _isOperator(false)
{}

// Main constructor - used when accepting a new connection
Client::Client(int fd, const std::string& ip)
    : _fd(fd)
    , _ip(ip)
    , _recvBuffer("")
    , _nickname("*")       // "*" is the standard IRC placeholder for "no nick"
    , _username("")
    , _realname("")
    , _hasPassword(false)
    , _hasNick(false)
    , _hasUser(false)
    , _isOperator(false)
{}

Client::~Client()
{}  // We do not close the fd here because the Server manages it
    // Avoid double-close if the object is copied


/*
** ==========================================================================
** BASIC GETTERS
** ==========================================================================
*/

int Client::getFd() const {
    return _fd;
}

const std::string& Client::getIp() const {
    return _ip;
}

const std::string& Client::getNickname() const {
    return _nickname;
}

const std::string& Client::getUsername() const {
    return _username;
}

const std::string& Client::getRealname() const {
    return _realname;
}

const std::string& Client::getRecvBuffer() const {
    return _recvBuffer;
}

/*
** ==========================================================================
** STATE GETTERS
** ==========================================================================
*/

bool Client::hasPassword() const {
    return _hasPassword;
}

bool Client::hasNick() const {
    return _hasNick;
}

bool Client::hasUser() const {
    return _hasUser;
}

// A client is "registered" when it has completed all 3 steps: PASS + NICK + USER
// Only then can it use the rest of the IRC commands (JOIN, PRIVMSG, etc.)
bool Client::isRegistered() const {
    return _hasPassword && _hasNick && _hasUser;
}

bool Client::isOperator() const {
    return _isOperator;
}

/*
** ==========================================================================
** SETTERS
** ==========================================================================
*/

void Client::setNickname(const std::string& nickname) {
    _nickname = nickname;
}

void Client::setUsername(const std::string& username) {
    _username = username;
}

void Client::setRealname(const std::string& realname) {
    _realname = realname;
}

void Client::setHasPassword(bool value) {
    _hasPassword = value;
}

void Client::setHasNick(bool value) {
    _hasNick = value;
}

void Client::setHasUser(bool value) {
    _hasUser = value;
}

void Client::setOperator(bool value) {
    _isOperator = value;
}

/*
** ==========================================================================
** RECEIVE BUFFER MANAGEMENT
** ==========================================================================
**
** Why do we need a buffer?
** 
** TCP is a STREAM protocol, not a message protocol. This means:
** 
** 1. Data can arrive FRAGMENTED:
**    Client sends: "NICK pepe\r\n"
**    Server receives: "NICK " ... then ... "pepe\r\n"
**
** 2. Data can arrive GROUPED:
**    Client sends: "NICK pepe\r\n" and then "JOIN #42\r\n"
**    Server receives: "NICK pepe\r\nJOIN #42\r\n" (all together)
**
** Solution: We accumulate everything in a buffer and extract complete commands
** (ending in \r\n) when they are ready.
*/

void Client::appendToBuffer(const std::string& data) {
    _recvBuffer += data;
}

void Client::clearBuffer() {
    _recvBuffer.clear();
}

// Extracts ONE complete command from the buffer (up to \r\n or \n)
// If there is no complete command, returns an empty string
std::string Client::extractCommand()
{
    // Look for the end of line (IRC uses \r\n, but we accept \n for compatibility)
    std::string::size_type pos = _recvBuffer.find("\r\n");
    
    if (pos != std::string::npos)
    {
        // Extract the command (without the \r\n)
        std::string command = _recvBuffer.substr(0, pos);
        
        // Remove the command from the buffer (including the \r\n)
        _recvBuffer.erase(0, pos + 2);
        
        return command;
    }
    
    // Also try with just \n (for compatibility with telnet/nc without -C)
    pos = _recvBuffer.find("\n");
    if (pos != std::string::npos)
    {
        std::string command = _recvBuffer.substr(0, pos);
        _recvBuffer.erase(0, pos + 1);
        
        // Remove \r if it was at the end (case of split \r\n)
        if (!command.empty() && command[command.length() - 1] == '\r')
            command.erase(command.length() - 1);
        
        return command;
    }
    
    // No complete command yet
    return "";
}

/*
** ==========================================================================
** MESSAGE SENDING
** ==========================================================================
**
** For a single client
**
*/

/*
** send() - Queues a message to send
** ──────────────────────────────────────
** Adds the message to the send buffer and tries to send immediately.
** If it cannot send everything, the rest stays in _sendBuffer to be sent
** when poll() detects POLLOUT.
*/
void Client::send(const std::string& message) {
    _sendBuffer += message;
}

/*
** flushSendBuffer() - Tries to send pending data
** ────────────────────────────────────────────────────────
** Returns when:
** - Everything was sent (buffer is empty)
** - The socket blocked (EAGAIN/EWOULDBLOCK) → data remains pending
** - Connection error → should be handled in the main loop
*/
void Client::flushSendBuffer() {
    if (_sendBuffer.empty())
        return;

    ssize_t sent = ::send(_fd, _sendBuffer.c_str(), _sendBuffer.size(), 0);

    if (sent > 0)
        _sendBuffer.erase(0, sent);
}

/*
** hasPendingData() - Checks if there is pending data to send
*/
bool Client::hasPendingData() const {
    return !_sendBuffer.empty();
}

/*
** ==========================================================================
** UTILITIES
** ==========================================================================
*/

// Returns the client's IRC "prefix"
// Format: nick!user@host
// Example: "pepe42!pepe@127.0.0.1"
//
// This prefix is used in messages the server relays to other clients
// Example: ":pepe42!pepe@127.0.0.1 PRIVMSG #general :Hello everyone!"
std::string Client::getPrefix() const {
    return _nickname + "!" + _username + "@" + _ip;
}

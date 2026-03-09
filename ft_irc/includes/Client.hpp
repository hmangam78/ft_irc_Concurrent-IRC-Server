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
#include <netinet/in.h> // For sockaddr_in

/*
** ==========================================================================
** CLIENT CLASS - Represents a user connected to the IRC server
** ==========================================================================
**
** Each client has:
** - A socket (fd) for communication
** - A buffer to accumulate partial data (TCP is a stream, not messages)
** - Registration state (PASS -> NICK -> USER -> Registered!)
** - IRC identity (nickname, username, realname)
**
** IRC REGISTRATION FLOW:
** ┌─────────────┐    PASS    ┌─────────────┐    NICK    ┌─────────────┐
** │  CONNECTED  │ ────────── │  PASS_OK    │ ────────── │   NICK_OK   │
** └─────────────┘            └─────────────┘            └──────┬──────┘
**                                                              │ USER
**                                                              ▼
**                                                       ┌─────────────┐
**                                                       │ REGISTERED  │
**                                                       └─────────────┘
*/

class Client {
    private:
        int                 _fd;          // Socket (File Descriptor)
        std::string         _ip;          // IP address (for logs and bans)
        
        // --- Receive buffer ---
        // TCP can send fragmented data. Example: "NICK pe" then "pe\r\n"
        // We accumulate data here until a complete command (\r\n) is found
        std::string         _recvBuffer;
        std::string         _sendBuffer;  // Pending outgoing buffer
        
        // --- IRC identity ---
        std::string         _nickname;    // Visible name in chat
        std::string         _username;    // Identifier (part of hostmask)
        std::string         _realname;    // User's real name

        // --- Connection state ---
        bool                _hasPassword;  // Has sent correct PASS?
        bool                _hasNick;      // Has a valid nickname?
        bool                _hasUser;      // Has sent the USER command?
        bool                _isOperator;   // Is server operator? (not channel operator)

    public:
        // === CONSTRUCTORS AND DESTRUCTOR ===
        Client();                              // Default constructor (required for std::map)
        Client(int fd, const std::string& ip); // Main constructor
        ~Client();

        // === GETTERS ===
        int                 getFd() const;
        const std::string&  getIp() const;
        const std::string&  getNickname() const;
        const std::string&  getUsername() const;
        const std::string&  getRealname() const;
        const std::string&  getRecvBuffer() const;
        
        // === STATE GETTERS ===
        bool                hasPassword() const;
        bool                hasNick() const;
        bool                hasUser() const;
        bool                isRegistered() const;  // true if PASS + NICK + USER are set
        bool                isOperator() const;

        // === SETTERS ===
        void                setNickname(const std::string& nickname);
        void                setUsername(const std::string& username);
        void                setRealname(const std::string& realname);
        void                setHasPassword(bool value);
        void                setHasNick(bool value);
        void                setHasUser(bool value);
        void                setOperator(bool value);

        // === BUFFER HANDLING ===
        void                appendToBuffer(const std::string& data);
        void                clearBuffer();
        
        // Extracts and returns ONE complete command from the buffer (up to \r\n or \n)
        // If no complete command is available, returns an empty string
        std::string         extractCommand();

        // === MESSAGE SENDING ===
        void                send(const std::string& message);
        void                flushSendBuffer();              // Attempts to send pending data
        bool                hasPendingData() const;         // Is there data waiting to be sent?

        // === UTILITIES ===
        // Returns the IRC "prefix" of the client: nick!user@host
        // Example: "pepe42!pepe@127.0.0.1"
        std::string         getPrefix() const;
};

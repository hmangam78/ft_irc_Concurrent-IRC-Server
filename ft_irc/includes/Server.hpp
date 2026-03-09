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

#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <poll.h>
#include <map>
#include "Client.hpp"
#include "Parser.hpp"
#include "Channel.hpp"
#include "Bot.hpp"

class CommandExecutor;

/*
** ==========================================================================
** SERVER CLASS - Core of the IRC server
** ==========================================================================
**
** Manages:
** - Server socket (listens for incoming connections)
** - List of connected clients using poll()
** - Accepting new connections
** - Reading/writing client messages
**
** I/O ARCHITECTURE:
** ----------------
** Uses poll() to multiplex I/O in a single thread:
**
** ┌───────────────┐         ┌───────────────┐         ┌───────────────┐
** │   Client 1    │         │   Client 2    │         │   Client N    │
** └───────┬───────┘         └───────┬───────┘         └───────┬───────┘
**         │                         │                         │
**         └─────────────────────────┴─────────────────────────┘
**                          │
**                          ▼
**                   ┌───────────────┐
**                   │    poll()     │ ← Waits for events on all sockets
**                   └───────┬───────┘
**                           │
**                           ▼
**                   ┌───────────────┐
**                   │    SERVER     │ ← Processes events one by one
**                   └───────────────┘
*/

class Server {
    private:
        int                             _port;          // Listening port (e.g. 6667)
        int                             _server_fd;     // Server socket (listens for connections)
        sockaddr_in                     _addr;          // Server address (IP + port)
        
        // --- File descriptor management with poll() ---
        // poll() allows monitoring multiple sockets efficiently
        // Each pollfd contains: fd, events to monitor (POLLIN/POLLOUT), and received events
        std::vector<struct pollfd>      _fds;           // List of client sockets
        struct pollfd                   _server_pollfd; // Server pollfd (used to accept connections)
		std::map<int, Client>		    _clients;
        std::map<std::string, Channel>  _channels;
		std::string					    _password;
        CommandExecutor*                _executor;
        Client                          _bot;

    public:
        // === CONSTRUCTORS AND DESTRUCTOR ===
        Server(int port);                           // Initializes and starts the server
        Server(int port, std::string password);		// Initializes and starts the server with a password
        ~Server(void);                              // Closes sockets and cleans up resources

		// === SETTERS ===
		void				set_password(std::string& password);
        Channel*            setChannel(const std::string& name, Client& client);

        // === GETTERS ===
        int                                 get_fd(void) const;
        size_t                              get_pollfds_size(void) const;
        struct pollfd*                      get_fds(int index);
        const std::string&                  getPassword() const;
        bool                                isNickNameInUse(const std::string& nick);
        Client*                             getClientByNick(const std::string& nick);
        Channel*                            getChannel(const std::string& name);
        std::map<std::string, Channel>		getAllChannels(void) const;
        std::map<std::string, Channel>&     getChannels();

        // === CLIENT MANAGEMENT ===
        void                addClientfd(struct pollfd& client_pollfd);
        void                closeClientfd(int index);
        void                deleteClient(int index);
        void                disconnectClient(int fd);
        void                removeClientFromAllChannels(Client* client);
        void                cleanupClient(size_t index);
        
        // === NETWORK OPERATIONS ===
        void                acceptNewClient(void);             // Accepts a new connection (when _server_fd has POLLIN)
        bool                handleClientMessage(size_t index); // Reads and processes a client message
        void                updatePollEvents();                // Updates POLLOUT based on sendBuffer state
        void                handleClientWrite(size_t index);   // Sends pending data

        // === EMPTY CHANNEL MANAGEMENT ===
        void                removeChannel(const std::string& name);
};

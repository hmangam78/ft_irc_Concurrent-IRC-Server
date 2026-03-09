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

#include "../includes/Server.hpp"
#include "../includes/CommandExecutor.hpp"

/*
** ==========================================================================
** CONSTRUCTOR - IRC Server Initialization
** ==========================================================================
**
** Steps to create a TCP socket server:
**
** 1. socket()  - Creates the socket file descriptor
** 2. bind()    - Binds the socket to a specific port
** 3. listen()  - Marks the socket as "passive" (accepts connections)
** 4. accept()  - Accepts incoming connections (done in the main loop)
**
** Why O_NONBLOCK?
** --------------
** In blocking mode, recv() and accept() would pause the program until data arrives.
** With O_NONBLOCK + poll(), we can monitor multiple clients simultaneously
** without threads or blocking.
**
** What is INADDR_ANY?
** -------------------
** Means "listen on all available network interfaces"
** (127.0.0.1, 192.168.x.x, etc.)
*/

Server::Server(int port)
{
    _port = port;
    initBot(_bot);
    
    // 1. Create the socket
    // AF_INET = IPv4, SOCK_STREAM = TCP (reliable connection)
    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_server_fd < 0)
    {
        throw std::runtime_error("socket()");
    }

    // Enable SO_REUSEADDR to reuse the port immediately
    // Without this, after closing the server the port remains in TIME_WAIT (~60s)
    // and cannot be reused until that time expires
    int opt = 1;
    if (setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        close(_server_fd);
        throw std::runtime_error("setsockopt");
    }

    // Set socket to NON-BLOCKING
    // This allows using poll() without getting stuck in recv() or accept()
    fcntl(_server_fd, F_SETFL, O_NONBLOCK);
    
    // 2. Configure the server address
    std::memset(&_addr, 0, sizeof(_addr));          // Clear the structure
    _addr.sin_family = AF_INET;                      // IPv4
    _addr.sin_addr.s_addr = INADDR_ANY;              // Listen on all interfaces
    _addr.sin_port = htons(_port);                   // Port (host to network byte order)
    
    // 3. Bind the socket to the port
    if (bind(_server_fd, (sockaddr*)&_addr, sizeof(_addr)) < 0)
    {
        close(_server_fd);
        throw std::runtime_error("bind");
    }
    
    // 4. Set the socket to listen mode
    // SOMAXCONN = maximum number of pending connections the OS can queue
    if (listen(_server_fd, SOMAXCONN) < 0)
    {
        close(_server_fd); // release fd before exiting
        throw std::runtime_error("listen");
    }

    
    std::cout << "Server initialized correctly" << std::endl;

    // 5. Prepare pollfd for the server socket
    // POLLIN = "notify me when there is data to read"
    // For the server, POLLIN = "there is an incoming connection waiting"
    _server_pollfd.fd = _server_fd;
    _server_pollfd.events = POLLIN;
    _server_pollfd.revents = 0;
    _fds.push_back(_server_pollfd);
    _executor = new CommandExecutor(this);
}


Server::Server(int port, std::string password)
{
    _port = port;
    initBot(_bot);
    
    // 1. Create the socket
    // AF_INET = IPv4, SOCK_STREAM = TCP (reliable connection)
    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_server_fd < 0)
    {
        throw std::runtime_error("socket()");
    }

    // Enable SO_REUSEADDR to reuse the port immediately
    // Without this, after closing the server the port remains in TIME_WAIT (~60s)
    // and cannot be reused until that time expires
    int opt = 1;
    if (setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        close(_server_fd);
        throw std::runtime_error("setsockopt");
    }

    // Set socket to NON-BLOCKING
    // This allows using poll() without getting stuck in recv() or accept()
    fcntl(_server_fd, F_SETFL, O_NONBLOCK);
    
    // 2. Configure the server address
    std::memset(&_addr, 0, sizeof(_addr));          // Clear the structure
    _addr.sin_family = AF_INET;                      // IPv4
    _addr.sin_addr.s_addr = INADDR_ANY;              // Listen on all interfaces
    _addr.sin_port = htons(_port);                   // Port (host to network byte order)
    
    // 3. Bind the socket to the port
    if (bind(_server_fd, (sockaddr*)&_addr, sizeof(_addr)) < 0)
    {
        close(_server_fd);
        throw std::runtime_error("bind");
    }
    
    // 4. Set the socket to listen mode
    // SOMAXCONN = maximum number of pending connections the OS can queue
    if (listen(_server_fd, SOMAXCONN) < 0)
    {
        close(_server_fd); // release fd before exiting
        throw std::runtime_error("listen");
    }

    
    std::cout << "Server initialized correctly" << std::endl;

    // 5. Prepare pollfd for the server socket
    // POLLIN = "notify me when there is data to read"
    // For the server, POLLIN = "there is an incoming connection waiting"
    _server_pollfd.fd = _server_fd;
    _server_pollfd.events = POLLIN;
    _server_pollfd.revents = 0;
    _fds.push_back(_server_pollfd);
    _executor = new CommandExecutor(this);

    _password = password;
}

// Destructor - Cleans up all resources
// Closes the server socket AND all connected client sockets
Server::~Server(void)
{
    // Send shutdown message to all connected clients
    std::string shutdown_msg = "ERROR :Server shutting down\r\n";
    for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
        send(it->first, shutdown_msg.c_str(), shutdown_msg.length(), 0);
    
    // Close all sockets
    for (size_t i = 0; i < _fds.size(); i++)
        close(_fds[i].fd);
    delete _executor;
}



/*
** ==========================================================================
** GETTERS
** ==========================================================================
*/

int Server::get_fd(void) const
{
	return _server_fd;
}

size_t Server::get_pollfds_size(void) const
{
	return (_fds.size());
}

const std::string& Server::getPassword() const
{
    return _password;
}

// Returns a pointer to a specific pollfd
// Used in the main loop to check events (revents)
struct pollfd* Server::get_fds(int index)
{
	if (index < 0 || (size_t)index >= _fds.size())
	return NULL;
    return &_fds[index];
}

bool	Server::isNickNameInUse(const std::string& nick)
{
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); it++)
	{
		if (it->second.getNickname() == nick)
			return true;
	}
	return false;
}

// WARNING!!!!! The pointer must be used immediately after extracting it
// If the client disconnects before it is used, it will be invalid
Client*	Server::getClientByNick(const std::string& nick)
{
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); it++)
	{
		if (it->second.getNickname() == nick)
			return &(it->second);
	}
	return NULL;
}

Channel* Server::getChannel(const std::string& name)
{
    std::map<std::string, Channel>::iterator it = _channels.find(name);

    if (it == _channels.end())
        return NULL;

    return &it->second;
}

std::map<std::string, Channel>& Server::getChannels()
{
    return _channels;
}

std::map<std::string, Channel> Server::getAllChannels(void) const
{
    return _channels;
}

/*
** ==========================================================================
** SETTERS
** ==========================================================================
*/

void	Server::set_password(std::string& password)
{
	_password = password;
}

Channel* Server::setChannel(const std::string& name, Client& client)
{
    // Search for existing channel
    std::map<std::string, Channel>::iterator it = _channels.find(name);

    if (it != _channels.end())
    {
        // Channel exists → return pointer
        return &it->second;
    }

    // Channel does not exist → create
    Channel channel(name);

    // Add client as member and operator
    channel.addMember(&client);      // client joins the channel
    channel.addOperator(&client);    // first client is operator

    // Insert into the map
    _channels[name] = channel;

    // Return pointer to the channel in the map
    return &_channels[name];
}

/*
** ==========================================================================
** CLIENT MANAGEMENT
** ==========================================================================
*/

// Adds a new client to the pollfds list
// Now poll() will also monitor this socket in each iteration
void Server::addClientfd(struct pollfd& client_pollfd)
{
    _fds.push_back(client_pollfd);
}

// Closes the socket of a specific client
// Called when the client disconnects or there is an error
void Server::closeClientfd(int index)
{
    if (index >= 0 && (size_t)index < _fds.size())
        close(_fds[index].fd);
}

// Removes a client from the pollfds vector
// After this, poll() will no longer monitor this socket
void Server::deleteClient(int index)
{
    if (index >= 0 && (size_t)index < _fds.size())
        _fds.erase(_fds.begin() + index);
}

void Server::disconnectClient(int fd)
{
    // 1. Find the index in the _fds vector
    int index = -1;
    for (size_t i = 0; i < _fds.size(); ++i) {
        if (_fds[i].fd == fd) {
            index = static_cast<int>(i);
            break;
        }
    }

    // 2. If found, close socket and remove from pollfds
    if (index != -1) {
        closeClientfd(index);
        deleteClient(index);
    } else {
        // In case it is not in _fds but the socket is still open (rare)
        close(fd);
    }

    // 3. Remove from the clients map
    // NOTE: This destroys the Client object, so any reference
    // to it (such as the one passed to cmdQUIT) will be invalid after this.
    _clients.erase(fd);
    std::cout << "Client disconnected. FD: " << fd << std::endl;
}

/*
** ==========================================================================
** NETWORK OPERATIONS
** ==========================================================================
*/

/*
** acceptNewClient() - Accepts a new incoming connection
** ────────────────────────────────────────────────────────
** 
** Called when poll() detects POLLIN on the server socket.
** This means a client is trying to connect.
** 
** Process:
** 1. accept() creates a NEW socket to talk to that client
** 2. We configure the new socket as NON-BLOCKING
** 3. Add it to _fds so poll() monitors it too
** 
** Why does accept() create a new socket?
** ───────────────────────────────────────
** The server socket (_server_fd) is like a "receptionist's phone":
** it only receives calls. When someone calls, accept() creates
** a new "direct line" (client_fd) to talk to that client.
** 
** This way, the server can keep accepting new connections while
** talking to existing clients.
*/
void Server::acceptNewClient(void)
{
    sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    // accept() returns a new socket (client_fd) to communicate with the client
    // It also fills client_addr with the client's IP and port
    int client_fd = accept(_server_fd, (sockaddr*)&client_addr, &client_len);

    if (client_fd >= 0)
    {
        // CRITICAL: The new socket must also be NON-BLOCKING
        // Otherwise, a recv() on this socket could block the entire server
        fcntl(client_fd, F_SETFL, O_NONBLOCK);
        // Convert IP to string
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip_str, INET_ADDRSTRLEN);

        // Create Client object
        _clients[client_fd] = Client(client_fd, std::string(ip_str));

        // Prepare the pollfd structure for this client
        struct pollfd client_pollfd;
        client_pollfd.fd = client_fd;
        client_pollfd.events = POLLIN;      // We want to know when it sends data
        client_pollfd.revents = 0;
        
        // Add it to the vector - now poll() will also monitor this socket
        _fds.push_back(client_pollfd);
        
        std::cout << "New client accepted. FD: " << client_fd << std::endl;

        _clients[client_fd].send(
			":bot PRIVMSG " + _clients[client_fd].getNickname() +
			" :Options are !help, !time, !hi, !joke, !channels, !buddies, !mychannels" + "\r\n"
		);
    }
}

/*
** handleClientMessage() - Reads and processes data from a client
** ──────────────────────────────────────────────────────────
** 
** Called when poll() detects POLLIN on a client socket.
** This means the client has sent data.
** 
** Returns:
** - true:  The client is still connected, keep the index
** - false: The client disconnected, adjust the loop index
** 
** What happens when recv() returns <= 0?
** ─────────────────────────────────────
** bytes == 0  → The client closed the connection cleanly (Ctrl+C, exit...)
** bytes < 0   → Network error or abrupt disconnect
** 
** In both cases: we close the socket and remove the pollfd
*/
bool Server::handleClientMessage(size_t index)
{
    char	buffer[1024];
	int		fd = get_fds(index)->fd;
    
    // Try to read data from the client
    // Since the socket is NON-BLOCKING, recv() returns immediately
    ssize_t bytes = recv(fd, buffer, sizeof(buffer) - 1, 0);

    if (bytes <= 0)
    {
        // The client disconnected (cleanly or due to error)
        std::cout << "Client disconnected. FD: " << get_fds(index)->fd << std::endl;
        removeClientFromAllChannels(&_clients[fd]);
        _clients.erase(fd);
        closeClientfd(index);   // Close the socket
        deleteClient(index);    // Remove from the poll() list
        
        return false;           // Indicate to the caller to adjust the loop index
    }
    else
    {
        // Data received
        buffer[bytes] = '\0';  // Convert to C-string
		_clients[fd].appendToBuffer(std::string(buffer));
        std::string command;
        while (!(command = _clients[fd].extractCommand()).empty())
        {
            IRCMessage msg = Parser::parse(command);
            if (msg.empty())
            {
                // No command, ignoring
                continue;
            }
            _executor->execute(_clients[fd], msg);
        }        
    }
    return true;  // The client is still connected
}

void Server::removeChannel(const std::string& name) {
    _channels.erase(name);
}

void Server::removeClientFromAllChannels(Client* client) {
    std::vector<std::string> emptyChannels;

    for (std::map<std::string, Channel>::iterator it = _channels.begin(); it != _channels.end(); it++) {
        if (it->second.isMember(client)) {
            std::string quitMsg = ":" + client->getPrefix() + " QUIT :Client disconnected";
            it->second.broadcast(quitMsg, client);
            bool wasOperator = it->second.isOperator(client);
            bool wasOnlyOperator = wasOperator && (it->second.getOperatorCount() == 1);
            it->second.removeMember(client);
            if (wasOnlyOperator && !it->second.isEmpty()) {
                Client* newOp = it->second.promoteFirstMember();
                std::string modeMsg = ":" + std::string(SERVER_NAME) + " MODE " + it->first + " +o " + newOp->getNickname();
                    it->second.broadcast(modeMsg);
            }

            if (it->second.isEmpty())
                emptyChannels.push_back(it->first);
        }
    }
    for (size_t i = 0; i < emptyChannels.size(); i++)
        _channels.erase(emptyChannels[i]);
}

/*
** updatePollEvents() - Updates poll events for each client
** ─────────────────────────────────────────────────────────────────────
** If a client has pending data in its sendBuffer, we activate POLLOUT
** so that poll() notifies us when the socket is ready to write.
*/
void Server::updatePollEvents() {
    for (size_t i = 1; i < get_pollfds_size(); i++) { // i = 0 es el servidor
        int fd = _fds[i].fd;
        std::map<int, Client>::iterator it = _clients.find(fd);

        if (it != _clients.end() && it->second.hasPendingData())
            _fds[i].events = POLLIN | POLLOUT;
        else
            _fds[i].events = POLLIN;
    }
}

/*
** handleClientWrite() - Envía datos pendientes de un cliente
*/
void Server::handleClientWrite(size_t idx) {
    int fd = _fds[idx].fd;
    std::map<int, Client>::iterator it = _clients.find(fd);

    if (it != _clients.end())
        it->second.flushSendBuffer();
}

/*
** cleanupClient() - Completely cleans a client by index in _fds
** Used when poll() detects POLLERR/POLLHUP
*/
void Server::cleanupClient(size_t index) {
    int fd = _fds[index].fd;
    
    std::map<int, Client>::iterator it = _clients.find(fd);
    if (it != _clients.end()) {
        removeClientFromAllChannels(&it->second);
        _clients.erase(it);
    }
    
    closeClientfd(index);
    deleteClient(index);
    
    std::cout << "Cleaned client (POLLERR/POLLHUP) FD: " << fd << std::endl;
}

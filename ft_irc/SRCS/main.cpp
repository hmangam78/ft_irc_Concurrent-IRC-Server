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

#include "../includes/irc.hpp"

// Main server loop: handles all incoming and outgoing events using poll()
void serverLoop(Server* server)
{
	while (g_running)
	{
		server->updatePollEvents(); // Update poll events (POLLOUT if there is pending data)
		// 3. CALL POLL
		// &fds[0] gives the address of the first element (C-style array)
		// -1 means infinite timeout (waits until something happens)
		int ret = poll(server->get_fds(0), server->get_pollfds_size(), -1);

		if (ret < 0)
		{
			if (!g_running)   // Ctrl+C
				break;

			if (errno == EINTR)
				continue;     // spurious signal

			perror("poll error");
			break;
		}

		// 4. LOOP THROUGH ALL SOCKETS TO SEE WHO RAISED THEIR HAND
		for (size_t i = 0; i < server->get_pollfds_size(); i++) {
			// If nothing happened on this socket, skip to the next
			if (server->get_fds(i)->revents == 0)
				continue;

			if (server->get_fds(i)->revents & (POLLERR | POLLHUP)) {
				if (server->get_fds(i)->fd != server->get_fd()) {
					server->cleanupClient(i);
					i--;
					continue;
				}
			}

			// CASE A: Event is on the SERVER socket -> NEW CONNECTION
			if (server->get_fds(i)->fd == server->get_fd() && (server->get_fds(i)->revents & POLLIN))
				server->acceptNewClient();

			// CASE B: Client can write (has pending data)
			else if (server->get_fds(i)->revents & POLLOUT)
				server->handleClientWrite(i);

			// CASE C: Event is on another socket -> A CLIENT IS TALKING
			else if (server->get_fds(i)->revents & POLLIN)
				if (!server->handleClientMessage(i))
					i--;
		}
	}
}

// Helper to initialize the server with only a port
Server* server_init(int port)
{
	try
	{
		return new Server(port);
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return NULL;
	}
}

// Helper to initialize the server with port and password
Server* server_init(int port, std::string password)
{
	try
	{
		return new Server(port, password);
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return NULL;
	}
}

// Entry point: parses arguments, sets up the server, and starts the main loop
int main(int argc, char** argv)
{
	int port;
	std::string password;

	if (argc != 3)
	{
		std::cout << "Wrong usage: use './ircserv <port> <password>'" << std::endl;
		return 1;
	}
	if (!validate_parameters(argv, port, password))
		return 1;

	setup_signals();
	Server* server = server_init(port, password);
	if (!server)
		return 1;

	displayWelcome();
	std::cout << "Server listening on port " << port << "..." << std::endl;
	serverLoop(server);

	cleanExit(server);
	return 0;
}
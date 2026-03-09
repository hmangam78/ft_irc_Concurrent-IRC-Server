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

/*
** all_digits()
** ------------
** Checks if a string contains only digit characters (0-9).
** Used for validating port numbers.
*/
bool all_digits(const std::string& port_string)
{
	if (port_string.empty())
		return false;
	for (size_t i = 0; i < port_string.length(); i++)
		if (!std::isdigit(port_string[i]))
			return false;
	return true;
}

/*
** validate_parameters()
** ---------------------
** Validates command-line parameters for port and password.
** Returns true if valid, false otherwise.
**
** Parameters:
**   argv     - Command-line arguments
**   port     - Output: validated port number
**   password - Output: validated password string
*/
bool validate_parameters(char** argv, int& port, std::string& password)
{
	std::string port_str(argv[1]);

	if (!all_digits(port_str))
	{
		std::cout << "Incorrect port number format" << std::endl;
		return false;
	}
	else if (port_str.length() > 5)
	{
		std::cout << "Out of range port number" << std::endl;
		return false;
	}
	port = atoi(port_str.c_str());
	if (port < 1024 || port > 65535)
	{
		std::cout << "Out of range port number" << std::endl;
		return false;
	}
	password = argv[2];
	return true;
}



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



#ifndef SIGNAL_HPP
#define SIGNAL_HPP

#include <signal.h>
#include <string.h>
#include <errno.h>
#include "Server.hpp"

/*
** ==========================================================================
** SIGNAL HANDLING - Graceful shutdown and signal management for IRC server
** ==========================================================================
**
** This header provides functions to handle Unix signals (SIGINT, SIGTERM, etc.)
** for cleanly shutting down the IRC server and releasing resources.
**
** - setup_signals(): Installs signal handlers for graceful shutdown (Ctrl+C, kill)
** - cleanExit(Server*): Cleans up server resources and exits the program
**
** Usage:
**   Call setup_signals() at the start of main() to ensure the server can exit
**   cleanly when interrupted.
*/

// Global flag set to 0 when a termination signal is received
extern volatile sig_atomic_t g_running;

// Installs signal handlers for SIGINT and SIGTERM
void setup_signals();

// Cleans up server resources and exits the program
void cleanExit(Server *server);

#endif

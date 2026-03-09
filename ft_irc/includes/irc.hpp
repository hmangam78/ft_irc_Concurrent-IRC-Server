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
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <vector>
#include <poll.h>
#include <cstdlib>
#include "Server.hpp"
#include "Signal.hpp"

// === STANDARD REPLY CODES ===
#define RPL_WELCOME				"001"
#define	RPL_YOURHOST			"002"
#define	RPL_CREATED				"003"
#define	RPL_MYINFO				"004"
#define	RPL_CHANNELMODEIS		"324"
#define	RPL_NOTOPIC				"331"
#define	RPL_TOPIC				"332"
#define	RPL_INVITING			"341"
#define	RPL_NAMREPLY			"353"
#define	RPL_ENDOFNAMES			"366"

// === ERROR CODES ===
#define	ERR_NOSUCHNICK			"401"
#define	ERR_NOSUCHCHANNEL		"403"
#define	ERR_CANNOTSENDTOCHAN	"404"
#define	ERR_NORECIPIENT			"411"
#define	ERR_NOTEXTTOSEND		"412"
#define ERR_UNKNOWNCOMMAND		"421"
#define	ERR_NONICKNAMEGIVEN		"431"
#define	ERR_ERRONEUSNICKNAME	"432"
#define	ERR_NICKNAMEINUSE		"433"
#define	ERR_USERNOTINCHANNEL	"441"
#define	ERR_NOTONCHANNEL		"442"
#define	ERR_USERONCHANNEL		"443"
#define	ERR_NOTREGISTERED		"451"
#define	ERR_NEEDMOREPARAMS		"461"
#define	ERR_ALREADYREGISTERED	"462"
#define	ERR_PASSWDMISMATCH		"464"
#define ERR_KEYSET				"467"
#define	ERR_CHANNELISFULL		"471"
#define ERR_UNKNOWNMODE			"472"
#define	ERR_INVITEONLYCHAN		"473"
#define ERR_BANNEDFROMCHAN      "474"
#define	ERR_BADCHANNELKEY		"475"
#define	ERR_CHANOPRIVSNEEDED	"482"
#define ERR_REASONTOOLONG       "501"
#define ERR_TOPICTOOLONG        "502"

#define	SERVER_NAME	"thelecheserver"

/* === Console Styling === */
void	displayWelcome(void);

/* === Parameter validation === */
bool	all_digits(const std::string& port_string);
bool	validate_parameters(char** argv, int& port, std::string& password);

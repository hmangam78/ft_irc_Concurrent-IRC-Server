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

#include "../includes/Bot.hpp"
#include "../includes/Client.hpp"
#include "../includes/Server.hpp"
#include <ctime>

// Initializes the bot client with default values
void	initBot(Client &bot)
{
	bot.setNickname(BOTNAME);
	bot.setUsername("IRCBot");
    bot.setRealname("The IRC Bot");
	bot.setHasPassword(true);
    bot.setHasNick(true);
    bot.setHasUser(true);
}

std::string getTime()
{
    std::time_t now = std::time(NULL);
    std::tm* localTime = std::localtime(&now);

    char buffer[20];

    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);

    return std::string(buffer);
}

// Which channel am I in, users in my channel
void handleBotMessage(Client& sender, const std::string& text, const Server& server)
{
	// give options
	if (text == "!help")
	{
		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :Options are !help, !time, !hi, !joke, !channels, !buddies, !mychannels" + "\r\n"
		);
	}
	// give the time
	else if (text == "!time")
	{
		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :Current time is " + getTime() + "\r\n"
		);
	}
	// says hi
	else if (text == "!hi")
	{
		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :Hi gorgeous... ;) " + "\r\n"
		);
	}
	// tells a joke
	else if (text == "!joke")
	{
		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :This is a joke!" + "\r\n"
		);
	}
	// lists all existing channels
	else if (text == "!channels")
	{
		std::map<std::string, Channel> mapChannels = server.getAllChannels();

		std::map<std::string, Channel>::iterator it;
		sender.send(":bot PRIVMSG " + sender.getNickname() + " :These are the channels!\r\n");
		for (it = mapChannels.begin(); it != mapChannels.end(); ++it)
		{
			std::string channelName = it->first;   // clave
			//Channel& value = it->second;   // valor
			sender.send(":bot PRIVMSG " + sender.getNickname() + " :" + it->first + "\r\n");
		}
		
	}
	// tells in which channels i am
	else if (text == "!mychannels")
	{
		std::map<std::string, Channel> mapChannels = server.getAllChannels();
		std::map<std::string, Channel>::iterator it;

		sender.send(":bot PRIVMSG " + sender.getNickname() + " :These are my channels!" + "\r\n");

		for (it = mapChannels.begin(); it != mapChannels.end(); ++it)
		{
			std::string channelName = it->first;   // clave
			Channel& channel = it->second;   // valor
			if (channel.isMember(&sender))
				sender.send(":bot PRIVMSG " + sender.getNickname() + " :" + it->first + "\r\n");
		}
		
	}
	// tells who is in my channel(s) by channel
	else if (text == "!buddies")
	{
		std::map<std::string, Channel> mapChannels = server.getAllChannels();

		std::map<std::string, Channel>::iterator it;

		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :These are the people in the channels I'm in!" + "\r\n"
		);
		
		for (it = mapChannels.begin(); it != mapChannels.end(); ++it)
		{
			std::string channelList = "";
			std::string channelName = it->first;   // key
			Channel& channel = it->second;   // value
			if (channel.isMember(&sender))
			{
				channelList += channelName;
				channelList += "->";
				channelList += "[" + channel.getMemberList() + "]";
				sender.send(":bot PRIVMSG " + sender.getNickname() + " :" + channelList + "\r\n");
			}
		}
		
	}
	else
	{
		sender.send(
			":bot PRIVMSG " + sender.getNickname() +
			" :Did you mean \"!help\" " + getTime() + "\r\n"
		);
	}
}

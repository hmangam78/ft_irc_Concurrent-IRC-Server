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

#include <vector>
#include <set>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include "Client.hpp"

/*
** ==========================================================================
** CHANNEL CLASS - Represents an IRC channel
** ==========================================================================
**
** A channel is a "group chat" where users can join and communicate.
** Each channel has:
** - A name (starts with # or &)
** - A list of members (users in the channel)
** - A list of operators (users with privileges)
** - An optional topic
** - Modes that control its behavior
**
** CHANNEL MODES (as per subject):
** -------------------------------
** +i : Invite-only    - Only invited users can join
** +t : Topic restrict - Only operators can change the topic
** +k : Key/Password   - Requires password to join
** +o : Operator       - Grants/removes operator privileges
** +l : Limit          - Limits the maximum number of users
**
** USER HIERARCHY IN A CHANNEL:
** ----------------------------
** ┌──────────────┐
** │   OPERATOR   │ → Can: kick, invite, topic, mode
** │    (@nick)   │
** └───────┬──────┘
**         │
** ┌───────▼──────┐
** │   MEMBER     │ → Can: send messages, view topic
** │    (nick)    │
** └──────────────┘
**
** The channel creator automatically becomes an operator.
*/

class Channel {
	private:
		std::string				_name;				// Channel name: "#general"
		std::string				_topic;				// Topic: "Welcome to 42"
		std::string				_password;			// Password if +k mode is active

		// --- User lists ---
		std::vector<Client*>	_members;			// All channel members
		std::set<int>			_operators;			// Operator FDs (O(log n) lookup)
		std::set<int>			_invited;			// Invited user FDs (for +i mode)

		// --- Channel modes ---
		bool					_inviteOnly;		// +i: Only invited users can join
		bool					_topicRestricted;	// +t: Only operators can change topic
		size_t					_userLimit; 		// +l: User limit (0 = unlimited)
        
	public:
		// === CONSTRUCTORS AND DESTRUCTOR ===
		Channel();
		Channel(const std::string& name);
		~Channel();

		// === GETTERS ===
		const std::string&	getName() const;
		const std::string&	getTopic() const;
		const std::string&	getPassword() const;
		size_t				getUserLimit() const;
		size_t				getMemberCount() const;

		// --- Mode getters ---
		bool				isInviteOnly() const;
		bool				isTopicRestricted() const;
		bool				hasPassword() const;
		bool				hasUserLimit() const;

		// --- User state getters ---
		bool				isMember(Client* client) const;
		bool				isMember(int fd) const;
		bool				isOperator(Client* client) const;
		bool				isOperator(int fd) const;
		bool				isInvited(Client* client) const;
		bool				isInvited(int fd) const;
		bool				isEmpty() const;

		// === SETTERS ===
		void				setTopic(const std::string& topic);
		void				setPassword(const std::string& password);
		void				setUserLimit(size_t limit);
		void				setInviteOnly(bool value);
		void				setTopicRestricted(bool value);

		// === MEMBER MANAGEMENT ===
		bool				addMember(Client* client);			// Add to channel
		void				removeMember(Client* client);		// Remove from channel
		void				removeMember(int fd);				// Remove by fd

		// === OPERATOR MANAGEMENT ===
		void				addOperator(Client* client);		// Add operator
		void				addOperator(int fd);
		void				removeOperator(Client* client);	// Remove operator
		void				removeOperator(int fd);
		Client*				promoteFirstMember();				// Promote first member to operator
		size_t				getOperatorCount() const;			// Number of operators

		// === INVITATION MANAGEMENT ===
		void				addInvite(Client* client);			// Add to invite list
		void				addInvite(int fd);
		void				removeInvite(Client* client);		// Remove from invite list
		void				removeInvite(int fd);
		void				clearInvites();						// Clear all invitations

		// === MESSAGE BROADCAST ===
		// Send a message to all channel members
		void				broadcast(const std::string& message);

		// Send a message to everyone EXCEPT the sender (PRIVMSG, PART, etc.)
		void				broadcast(const std::string& message, Client* except);
		void				broadcast(const std::string& message, int exceptFd);

		// === UTILITIES ===
		// Get member list as a string (for NAMES)
		// Format: "@op1 @op2 user1 user2" (@ indicates operator)
		std::string			getMemberList() const;

		// Get active modes as a string (for MODE query)
		// Example: "+itk" if invite-only, topic restricted and key are enabled
		std::string			getModeString() const;

		// Find a member by nickname (for KICK, MODE +o, etc.)
		Client*				findMemberByNick(const std::string& nickname) const;
};

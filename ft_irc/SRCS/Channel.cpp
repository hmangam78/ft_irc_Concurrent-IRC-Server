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

#include "../includes/Channel.hpp"

/*
** ==========================================================================
** CONSTRUCTORS AND DESTRUCTOR
** ==========================================================================
*/

// Default constructor - required for std::map
Channel::Channel()
    : _name("")
    , _topic("")
    , _password("")
    , _inviteOnly(false)
    , _topicRestricted(false)
    , _userLimit(0)
{}

// Main constructor - used when creating a new channel
Channel::Channel(const std::string& name)
    : _name(name)
    , _topic("")
    , _password("")
    , _inviteOnly(false)
    , _topicRestricted(false)
    , _userLimit(0)
{}

Channel::~Channel()
{
    // We do not delete the Client pointers because we do not own them
    // The Server manages the lifetime of Client objects
    _members.clear();
    _operators.clear();
    _invited.clear();
}

/*
** ==========================================================================
** BASIC GETTERS
** ==========================================================================
*/

const std::string& Channel::getName() const {
    return _name;
}

const std::string& Channel::getTopic() const {
    return _topic;
}

const std::string& Channel::getPassword() const {
    return _password;
}

size_t Channel::getUserLimit() const {
    return _userLimit;
}

size_t Channel::getMemberCount() const {
    return _members.size();
}

/*
** ==========================================================================
** MODE GETTERS
** ==========================================================================
*/

bool Channel::isInviteOnly() const {
    return _inviteOnly;
}

bool Channel::isTopicRestricted() const {
    return _topicRestricted;
}

bool Channel::hasPassword() const {
    return !_password.empty();
}

bool Channel::hasUserLimit() const {
    return _userLimit > 0;
}

/*
** ==========================================================================
** USER STATUS GETTERS
** ==========================================================================
**
** Check if a client has a specific role in the channel.
** Takes Client* and int (fd) as parameters for flexibility.
*/

bool Channel::isMember(Client* client) const {
    if (!client)
        return false;
    return isMember(client->getFd());
}

bool Channel::isMember(int fd) const {
    for (size_t i = 0; i < _members.size(); i++) {
        if (_members[i]->getFd() == fd)
            return true;
    }
    return false;
}

bool Channel::isOperator(Client* client) const {
    if (!client)
        return false;
    return isOperator(client->getFd());
}

bool Channel::isOperator(int fd) const {
    return _operators.find(fd) != _operators.end();
}

bool Channel::isInvited(Client* client) const {
    if (!client)
        return false;
    return isInvited(client->getFd());
}

bool Channel::isInvited(int fd) const {
    return _invited.find(fd) != _invited.end();
}

bool Channel::isEmpty() const {
    return _members.empty();
}

/*
** ==========================================================================
** SETTERS
** ==========================================================================
*/

void Channel::setTopic(const std::string& topic) {
    _topic = topic;
}

void Channel::setPassword(const std::string& password) {
    _password = password;
}

void Channel::setUserLimit(size_t limit) {
    _userLimit = limit;
}

void Channel::setInviteOnly(bool value) {
    _inviteOnly = value;
}

void Channel::setTopicRestricted(bool value) {
    _topicRestricted = value;
}

/*
** ==========================================================================
** MEMBER MANAGEMENT
** ==========================================================================
**
** Methods to add and remove members from the channel.
** A member is any user who is in the channel.
*/

/*
** addMember() - Adds a client to the channel
** ───────────────────────────────────────
** Returns true if added successfully, false if already a member.
** If it is the first member, they automatically become an operator.
*/
bool Channel::addMember(Client* client) {
    if (!client || isMember(client))
        return false;
    
    // If the channel was empty, the first user is an operator
    bool firstMember = _members.empty();
    
    _members.push_back(client);
    
    if (firstMember)
        addOperator(client);
    
    // If the user was invited, remove from the list (no longer needed)
    removeInvite(client);
    
    return true;
}

/*
** removeMember() - Removes a client from the channel
** ───────────────────────────────────────────
** Also removes them from operators if they were one.
*/
void Channel::removeMember(Client* client) {
    if (!client)
        return;
    removeMember(client->getFd());
}

Client* Channel::promoteFirstMember() {
    if (_members.empty())
        return NULL;

    addOperator(_members[0]);
    return _members[0];
}

void Channel::removeMember(int fd) {
    for (std::vector<Client*>::iterator it = _members.begin(); it != _members.end(); ++it) {
        if ((*it)->getFd() == fd) {
            bool wasOperator = isOperator(fd);
            _members.erase(it);
            removeOperator(fd);  // In case they were an operator
            // If they were the only operator and the channel is not empty, promote someone
            if (wasOperator && !_members.empty() && _operators.empty())
                promoteFirstMember();
            return;
        }
    }
}

/*
** ==========================================================================
** OPERATOR MANAGEMENT
** ==========================================================================
**
** Operators have special privileges:
** - Can use KICK to remove users
** - Can use INVITE to invite users (in +i mode)
** - Can change the TOPIC (if +t mode is active)
** - Can change the channel MODES
*/

void Channel::addOperator(Client* client) {
    if (!client)
        return;
    addOperator(client->getFd());
}

void Channel::addOperator(int fd) {
    _operators.insert(fd);
}

void Channel::removeOperator(Client* client) {
    if (!client)
        return;
    removeOperator(client->getFd());
}

void Channel::removeOperator(int fd) {
    _operators.erase(fd);
}

size_t Channel::getOperatorCount() const {
    return _operators.size();
}

/*
** ==========================================================================
** INVITATION MANAGEMENT
** ==========================================================================
**
** When the channel is in +i (invite-only) mode, only users who have been invited by an operator can join.
*/

void Channel::addInvite(Client* client) {
    if (!client)
        return;
    addInvite(client->getFd());
}

void Channel::addInvite(int fd) {
    _invited.insert(fd);
}

void Channel::removeInvite(Client* client) {
    if (!client)
        return;
    removeInvite(client->getFd());
}

void Channel::removeInvite(int fd) {
    _invited.erase(fd);
}

void Channel::clearInvites() {
    _invited.clear();
}

/*
** ==========================================================================
** BROADCAST MESSAGE MANAGEMENT
** ==========================================================================
**
** Sends a message to all members of the channel.
** Used for:
** - Notifying JOIN of new users
** - Distributing PRIVMSG to all
** - Notifying PART, KICK, MODE changes, etc.
*/

/*
** broadcast() - Sends a message to ALL members
** ─────────────────────────────────────────────────
** Used for JOIN (the joining user also sees the message)
*/
void Channel::broadcast(const std::string& message) {
    std::string fullMessage = message + "\r\n";
    for (size_t i = 0; i < _members.size(); i++) {
        send(_members[i]->getFd(), fullMessage.c_str(), fullMessage.length(), 0);
    }
}

/*
** broadcast() - Sends a message to all EXCEPT one
** ────────────────────────────────────────────────
** Used for PRIVMSG (the sender does not receive their own message)
*/
void Channel::broadcast(const std::string& message, Client* except) {
    if (!except) {
        broadcast(message);
        return;
    }
    broadcast(message, except->getFd());
}

void Channel::broadcast(const std::string& message, int exceptFd) {
    std::string fullMessage = message + "\r\n";
    for (size_t i = 0; i < _members.size(); i++) {
        if (_members[i]->getFd() != exceptFd)
            send(_members[i]->getFd(), fullMessage.c_str(), fullMessage.length(), 0);
    }
}

/*
** ==========================================================================
** UTILITIES
** ==========================================================================
*/

/*
** getMemberList() - Member list for NAMES command
** ───────────────────────────────────────────────────────
** Format: "@op1 @op2 user1 user2"
** The @ prefix indicates the user is a channel operator.
*/
std::string Channel::getMemberList() const {
    std::string list;
    for (size_t i = 0; i < _members.size(); i++) {
        if (i > 0)
            list += " ";
        // Add @ if user is an operator
        if (isOperator(_members[i]->getFd()))
            list += "@";
        list += _members[i]->getNickname();
    }
    return list;
}

/*
** getModeString() - Active channel modes
** ─────────────────────────────────────────
** Format: "+itk" (example with invite-only, topic restricted, key)
** Used to respond to "MODE #channel" without parameters.
*/
std::string Channel::getModeString() const {
    std::string modes = "+";
    
    if (_inviteOnly)
        modes += "i";
    if (_topicRestricted)
        modes += "t";
    if (hasPassword())
        modes += "k";
    if (hasUserLimit())
        modes += "l";
    
    // If there are no active modes, return empty string
    if (modes == "+")
        return "";
    
    return modes;
}

/*
** findMemberByNick() - Finds a member by their nickname
** ─────────────────────────────────────────────────────
** Used for commands like KICK, MODE +o, etc.
** Returns NULL if not found.
*/
Client* Channel::findMemberByNick(const std::string& nickname) const {
    for (size_t i = 0; i < _members.size(); i++) {
        if (_members[i]->getNickname() == nickname)
            return _members[i];
    }
    return NULL;
}

#pragma once

#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <algorithm>
#include <poll.h>
#include <map>
#include <sstream>

#define VERSION "v1.0.0"

#define RPL_WELCOME(hostname, nickName, nick, user, host) (std::string(":") + hostname + " 001 " + nickName + " :Welcome to the Internet Relay Network " + nick + "!" + user + "@" + host + "\r\n")
#define RPL_YOURHOST(hostname, nickName, nick, host) (std::string(":") + hostname + " 002 " + nickName + " :Your host is " + host + ", running version " + VERSION + "\r\n")
#define RPL_CREATED(hostname, nickName, nick, date) (std::string(":") + hostname + " 003 " + nickName + " :This server was created " + date + "\r\n")

#define RPL_NOTOPIC(hostname, nickName, nick, channel) (std::string(":") + hostname + " 331 " + nickName + " " + channel + " :No topic is set" + "\r\n")
#define RPL_TOPIC(hostname, nickName, nick, channel, topic) (std::string(":") + hostname + " 332 " + nickName + " " + channel + " :" + topic + "\r\n")
#define RPL_NAMEREPLY(hostname, nickName, nick, channel, users) (std::string(":") + hostname + " 353 " + nickName + " = " + channel + " :" + users + "\r\n")
#define RPL_ENDOFNAMES(hostname, nickName, nick, channel) (std::string(":") + hostname + " 366 " + nickName + " " + channel + " :End of /NAMES list" + "\r\n")

#define ERR_NOSUCHNICK(hostname, nickName, nick) (std::string(":") + hostname + " 401 " + nickName + " " + nick + " :No such nick/channel" + "\r\n")
#define ERR_NOSUCHCHANNEL(hostname, nickName, channel) (std::string(":") + hostname + " 403 " + nickName + " " + channel + " :No such channel" + "\r\n")
#define ERR_UNKNOWNCOMMAND(hostname, nickName, cmd) (std::string(":") + hostname + " 421 " + nickName + " " + cmd + " :Unknown command" + "\r\n")
#define ERR_NONICKNAMEGIVEN(hostname, nickName) (std::string(":") + hostname + " 431 " + nickName + " :No nickname given" + "\r\n")
#define ERR_ERRONEUSNICKNAME(hostname, nickName, nick) (std::string(":") + hostname + " 432 " + nickName + " " + nick + " :Erroneus nickname" + "\r\n")
#define ERR_NICKNAMEINUSE(hostname, nickName) (std::string(":") + hostname + " 433 " + nickName + " :Nickname is already in use" + "\r\n")
#define ERR_USERNOTINCHANNEL(hostname, nickName, nick, channel) (std::string(":") + hostname + " 441 " + nickName + " " + nick + " " + channel + " :They aren't on that channel" + "\r\n")
#define ERR_NOTONCHANNEL(hostname, nickName, channel) (std::string(":") + hostname + " 442 " + nickName + " " + channel + " :You're not on that channel" + "\r\n")
#define ERR_USERONCHANNEL(hostname, nickName, nick, channel) (std::string(":") + hostname + " 443 " + nickName + " " + nick + " " + channel + " :is already on channel" + "\r\n")
#define ERR_NOTREGISTERED(hostname, nickName) (std::string(":") + hostname + " 451 " + nickName + " :You have not registered" + "\r\n")
#define ERR_NEEDMOREPARAMS(hostname, nickName, cmd) (std::string(":") + hostname + " 461 " + nickName + " " + cmd + " :Not enough parameters\r\n")
#define ERR_ALREADYREGISTRED(hostname, nickName) (std::string(":") + hostname + " 462 " + nickName + " :Unauthorized command (already registered)" + "\r\n")
#define ERR_PASSWDMISMATCH(hostname, nickName) (std::string(":") + hostname + " 464 " + nickName + " :Password incorrect" + "\r\n")
#define ERR_CHANOPRIVSNEEDED(hostname, nickName, channel) (std::string(":") + hostname + " 482 " + nickName + " " + channel + " :You're not channel operator" + "\r\n")
#define ERR_UMODEUNKNOWNFLAG(hostname) (std::string(":") + hostname + " 501 " + ":Unknown MODE flag" + "\r\n")

#define RPL_WHOREPLY(channel, nickname, username, hostname, servername, nickname2, hopcount, realname) (":irc.bm.com 352 " + channel + " " + nickname + " " + username + " " + hostname + " " + servername + " " + nickname2 + " " + hopcount + " " + realname + " H :0 " + realname + "\r\n")

struct Channel;

struct ClientInfo
{
    std::string username;
    std::string hostname;
    std::string servername;
    std::string realname;
    std::string nick;
    std::string pass;
    std::string command;
    int client_fd;
    int pass_correct;
    int user_correct;
    int nick_correct;
    int _operator;
    
};

struct Channel
{
    std::string name;
    std::vector<ClientInfo> users;
    std::vector<int> operators;
    std::string topic;
};

class Server
{
    private:
        int socket_fd;
        std::string port;
        std::string pass;
        std::vector<int> clients;
        std::vector<ClientInfo> users;
        std::vector<struct pollfd> poll_fd;
        std::vector<Channel> channels;

    protected:

    public:
        Server(std::string, std::string);
        ~Server();
        void start();
        void setup();
        void userAccept();
        void takeMassage();
        std::string Prefix(ClientInfo) const;

        void precommands(std::string, int);
        bool commands(std::string, int);
        void WELCOME(int);
        void PASS(std::string, int);
        void NICK(std::string, int);
        void USER(ClientInfo &, std::string);
        void JOIN(std::string massage, int i);
        void PRIVMSG(std::string massage, int i);
        void KICK(std::string massage, int i);
        void MODE(std::string massage, int i);
        void WHO(std::string massage, int i);
        void TOPIC(std::string massage, int i);
        void LIST(std::string massage, int i);
        void INVITE(std::string massage, int i);
        void NOTICE(std::string massage, int i);
        void QUIT(std::string massage, int i);
};

void sender(int fd, const std::string msj);

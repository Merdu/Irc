#include "Server.hpp"

std::string Server::Prefix(ClientInfo users) const
{
    return ":" + users.nick + "!" + users.username + "@" + users.hostname;
}

void sender(int fd, const std::string msj)
{
    send(fd, msj.c_str(), msj.size(), 0);
}
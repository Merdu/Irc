#include "Server.hpp"

void Server::precommands(std::string massage, int i)
{
    if (massage.substr(0, 5) == "PASS ")
        PASS(massage, i);
    else if (users[i].user_correct == 0 && massage.substr(0, 5) == "USER " && users[i].pass_correct)
        USER(users[i], &massage[5]);
    else if (users[i].nick_correct == 0 && massage.substr(0, 5) == "NICK " && users[i].pass_correct && users[i].user_correct)
        NICK(massage, i);
    else
        sender(users[i].client_fd, ERR_UNKNOWNCOMMAND(users[i].hostname, users[i].nick, massage));
    if (users[i].pass_correct && users[i].user_correct && users[i].nick_correct)
    {
        std::cout << "Welcome " << users[i].nick << std::endl;
        WELCOME(i);
    }
}

bool Server::commands(std::string massage, int i)
{
    if (massage.substr(0, 4) == "WHO ")
        WHO(massage, i);
    else if (massage.substr(0, 4) == "LIST" && massage.length() == 4)
        LIST(massage, i);
    else if (massage.substr(0, 6) == "JOIN #")
        JOIN(massage, i);
    else if (massage.substr(0, 8) == "PRIVMSG ")
        PRIVMSG(massage, i);
    else if (massage.substr(0, 5) == "KICK ")
        KICK(massage, i);
    else if (massage.substr(0, 6) == "TOPIC ")
        TOPIC(massage, i);
    else if (massage.substr(0, 7) == "INVITE ")
        INVITE(massage, i);
    else if (massage.substr(0, 7) == "NOTICE ")
        NOTICE(massage, i);
    else if (massage.substr(0, 4) == "QUIT")
        QUIT(massage, i);
    else if (massage.substr(0, 5) == "MODE ")
        MODE(massage, i);
    else if (massage.substr(0, 4) == "PING")
        sender(users[i].client_fd, "PONG\r\n");
    else
    {
        sender(users[i].client_fd, ERR_UNKNOWNCOMMAND(users[i].hostname, users[i].nick, massage));
        return false;
    }
    return true;
}

void Server::LIST(std::string massage, int i)
{
    std::string tmp;
    std::string channel;
    std::istringstream tokenStream(massage);
    for (unsigned long j = 0; j < channels.size(); j++)
    {
        sender(users[i].client_fd, ":irc.bm.com 322 " + channels[j].name + " " + channels[j].name + " " + std::to_string(channels[j].users.size()) + " :" + channels[j].topic.c_str() + "\r\n");
    }
    sender(users[i].client_fd, ":irc.bm.com 323 " + channel + " :End of /LIST\r\n");
}

void Server::QUIT(std::string massage, int i)
{
    std::string tmp;
    std::string _msg;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, _msg);

    for (unsigned long j = 0; j < channels.size(); j++)
    {
        for (unsigned long k = 0; k < channels[j].users.size(); k++)
        {
            if (users[i].client_fd == channels[j].users[k].client_fd)
            {
                std::cout << users[i].nick << " has left the server" << std::endl;
                for (unsigned long m = 0; m < channels[j].operators.size(); m++)
                {
                    if (users[i].client_fd == channels[j].operators[m])
                        channels[j].operators.erase(channels[j].operators.begin() + m);
                }
                for (unsigned long b = 0; b < channels[j].users.size(); b++)
                {
                    sender(channels[j].users[b].client_fd, Prefix(users[i]) + " QUIT " + _msg + "\r\n");
                }
                channels[j].users.erase(channels[j].users.begin() + k);
            }
        }
    }
    close(users[i].client_fd);
    for (unsigned long t = 0; t < users.size(); t++)
    {
        if (users[t].client_fd == users[i].client_fd)
            users.erase(users.begin() + t);
    }
    poll_fd.erase(poll_fd.begin() + (i + 1));
}

void Server::TOPIC(std::string massage, int i)
{
    int isOperator = 1;
    std::string tmp;
    std::string channel, topic;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, channel, ' ');
    std::getline(tokenStream, topic);
    if (topic == "")
    {
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "TOPIC"));
        return;
    }
    if (topic[0] == ':')
        topic = topic.substr(1, topic.length() - 1);
    for (unsigned long j = 0; j < channels.size(); j++)
    {
        if (channels[j].name == channel)
        {
            for (unsigned long k = 0; k < channels[j].operators.size(); k++)
            {
                if (channels[j].operators[k] == users[i].client_fd)
                {
                    isOperator = 0;
                    for (unsigned long n = 0; n < channels[j].users.size(); n++)
                    {
                        channels[j].topic = topic.substr(0, topic.length());
                        if (channels[j].topic == "")
                            channels[j].topic = "No topic is set";
                        sender(channels[j].users[n].client_fd, RPL_TOPIC(channels[j].users[n].hostname, channels[j].users[n].nick, channels[j].users[n].nick, channel, topic));
                    }
                }
            }
        }
    }
    if (isOperator)
        sender(users[i].client_fd, ERR_CHANOPRIVSNEEDED(users[i].hostname, users[i].nick, channel));
}

void Server::WHO(std::string massage, int i)
{
    std::string tmp;
    std::string target;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, target, ' ');
    for (unsigned long j = 0; j < channels.size(); j++)
    {
        if (channels[j].name == target)
        {
            for (unsigned long k = 0; k < channels[j].users.size(); k++)
                sender(users[i].client_fd, RPL_WHOREPLY(channels[j].users[k].realname, channels[j].name.substr(1, channels[j].name.length() - 1), channels[j].users[k].username, "127.0.0.1", "irc.bm.com", channels[j].users[k].nick, "1", channels[j].users[k].realname));
        }
    }
}

void Server::MODE(std::string massage, int i)
{
    int flag = 1;
    int op = 1;
    if (massage.length() == 7 || massage.length() == 9)
        return;
    std::string tmp;
    std::string channel, mode, user;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, channel, ' ');
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, user, ' ');
    std::getline(tokenStream, mode, ' ');
    for (unsigned long j = 0; j < channels.size(); j++)
    {
        if (channels[j].name == channel)
        {
            flag = 0;
            for (unsigned long k = 0; k < channels[j].operators.size(); k++)
            {
                if (channels[j].operators[k] == users[i].client_fd)
                {
                    op = 0;
                    for (unsigned long m = 0; m < channels[j].users.size(); m++)
                    {
                        if (channels[j].users[m].nick == user)
                        {
                            if (mode == "+o")
                            {
                                channels[j].users[m]._operator = 1;
                                channels[j].operators.push_back(channels[j].users[m].client_fd);
                                for (unsigned long t = 0; t < channels[j].users.size(); t++)
                                    sender(channels[j].users[t].client_fd, Prefix(channels[j].users[m]) + " MODE " + channel + " +o " + user + "\r\n");
                            }
                            else if (mode == "-o")
                            {
                                channels[j].users[m]._operator = 0;
                                for (unsigned long t = 0; t < channels[j].operators.size(); t++)
                                {
                                    if (channels[j].operators[t] == channels[j].users[m].client_fd)
                                        channels[j].operators.erase(channels[j].operators.begin() + t);
                                }
                                for (unsigned long t = 0; t < channels[j].users.size(); t++)
                                    sender(channels[j].users[t].client_fd, Prefix(channels[j].users[m]) + " MODE " + channel + " -o " + user + "\r\n");
                            }
                            else
                                sender(users[i].client_fd, ERR_UMODEUNKNOWNFLAG(channels[j].users[m].hostname));
                        }
                    }
                }
            }
        }
    }
    if (flag)
        sender(users[i].client_fd, ERR_NOSUCHCHANNEL(users[i].hostname, users[i].nick, channel));
    else if (op)
        sender(users[i].client_fd, ERR_CHANOPRIVSNEEDED(users[i].hostname, users[i].nick, channel));
}

void Server::WELCOME(int i)
{
    std::string welcomeMessage = RPL_WELCOME(users[i].hostname, users[i].nick, users[i].nick, users[i].username, users[i].hostname) + "\r\n";
    std::string yourHostMessage = RPL_YOURHOST(users[i].hostname, users[i].nick, users[i].hostname, users[i].hostname) + "\r\n";
    std::string createdMessage = RPL_CREATED(users[i].hostname, users[i].nick, users[i].nick, "") + "\r\n";

    sender(users[i].client_fd, welcomeMessage.c_str());
    sender(users[i].client_fd, yourHostMessage.c_str());
    sender(users[i].client_fd, createdMessage.c_str());
}

void Server::KICK(std::string massage, int i)
{
    int flag = 1;
    int op = 1;
    int isUserChannel = 1;
    int isThisChannel = 1;

    std::string tmp;
    std::string channel, user;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, channel, ' ');
    std::getline(tokenStream, user, ' ');
    for (unsigned int a = 0; a < channels.size(); a++)
    {
        if (channels[a].name == channel)
        {
            flag = 0;
            for (unsigned int k = 0; k < channels[a].operators.size(); k++)
            {
                if (users[i].client_fd == channels[a].operators[k])
                {
                    op = 0;
                    if (user == "")
                        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, tmp));
                    for (unsigned long k = 0; k < channels[a].users.size(); k++)
                        sender(channels[a].users[k].client_fd, Prefix(users[i]) + " " + massage + "\r\n");
                    for (unsigned int t = 0; t < channels[a].users.size(); t++)
                    {
                        if (users[i].client_fd == channels[a].users[t].client_fd)
                            isThisChannel = 0;
                        if (channels[a].users[t].nick == user)
                        {
                            isUserChannel = 0;
                            for (unsigned long d = 0; d < channels[a].operators.size(); d++)
                                if (channels[a].operators[d] == channels[a].users[t].client_fd)
                                    channels[a].operators.erase(channels[a].operators.begin() + d);
                            channels[a].users.erase(channels[a].users.begin() + t);
                        }
                    }
                }
            }
        }
    }
    if (flag)
        sender(users[i].client_fd, ERR_NOSUCHCHANNEL(users[i].hostname, users[i].nick, channel));
    else if (op)
        sender(users[i].client_fd, ERR_CHANOPRIVSNEEDED(users[i].hostname, users[i].nick, channel));
    else if (isUserChannel)
        sender(users[i].client_fd, ERR_USERNOTINCHANNEL(users[i].hostname, users[i].nick, user, channel));
    else if (isThisChannel)
        sender(users[i].client_fd, ERR_NOTONCHANNEL(users[i].hostname, users[i].nick, channel));
}

void Server::NOTICE(std::string massage, int i)
{
    std::string tmp;
    std::string target, text;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, target, ' ');
    std::getline(tokenStream, text);
    if (target == "" || text == "")
    {
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "NOTICE"));
        return;
    }
    if (target[0] == '#')
    {
        for (unsigned long j = 0; j < channels.size(); j++)
        {
            if (channels[j].name == target)
            {
                for (unsigned int o = 0; o < channels[j].operators.size(); o++)
                {
                    if (users[i].client_fd == channels[j].operators[o])
                    {
                        for (unsigned long k = 0; k < channels[j].users.size(); k++)
                        {
                            sender(channels[j].users[k].client_fd, ":ADMIN!ADMIN@ADMIN NOTICE " + target + " " + text + "\r\n");
                        }
                    }
                }
            }
        }
    }
    else
        sender(users[i].client_fd, ERR_NOSUCHCHANNEL(users[i].hostname, users[i].nick, target));
}

void Server::PRIVMSG(std::string massage, int i)
{
    std::string tmp;
    std::string target, text;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, target, ' ');
    std::getline(tokenStream, text);
    if (target == "" || text == "")
    {
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "PRIVMSG"));
        return;
    }
    if (target[0] == '#')
    {
        if (text.substr(0, 5) == ":MODE" || text.substr(0, 4) == "MODE")
        {
            MODE(massage, i);
            return;
        }
        for (unsigned long j = 0; j < channels.size(); j++)
        {
            if (channels[j].name == target)
            {
                for (unsigned long k = 0; k < channels[j].users.size(); k++)
                {
                    if (int(users[i].client_fd) != int(channels[j].users[k].client_fd))
                        sender(channels[j].users[k].client_fd, Prefix(users[i]) + " " + massage + "\r\n");
                }
            }
        }
    }
    else
    {
        for (unsigned long j = 0; j < users.size(); j++)
        {
            if (users[j].nick == target)
            {
                sender(users[j].client_fd, Prefix(users[i]) + " " + massage + "\r\n");
                break;
            }
            else if (j == users.size() - 1)
                sender(users[i].client_fd, ERR_NOSUCHNICK(users[i].hostname, users[i].nick, target));
        }
    }
}

void Server::JOIN(std::string massage, int i)
{
    unsigned long h = 0;
    Channel tmp;
    std::string command, channel, text;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, command, ' ');
    std::getline(tokenStream, channel, ' ');
    std::getline(tokenStream, text);
    if (channel == "" || text != "")
    {
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "JOIN").c_str());
        return;
    }
    else if (channel[0] != '#' || channel.length() < 2)
    {
        sender(users[i].client_fd, ERR_NOSUCHCHANNEL(users[i].hostname, users[i].nick, channel));
        return;
    }
    tmp.topic = "";
    tmp.name = channel;
    tmp.users.push_back(users[i]);
    for (; h < channels.size(); h++)
    {
        if (channels[h].name == tmp.name)
            break;
    }
    if (channels.size() != 0 && h != channels.size())
    {
        for (unsigned long j = 0; j < channels[h].users.size(); j++)
            if (channels[h].users[j].nick == users[i].nick)
                return;
    }
    if (h != channels.size())
    {
        channels[h].users.push_back(users[i]);
        sender(users[i].client_fd, (Prefix(users[i]) + " JOIN " + massage.substr(5, massage.length() - 5) + "\r\n"));
        if (channels[h].topic != "")
            sender(users[i].client_fd, RPL_TOPIC(users[i].hostname, users[i].nick, users[i].nick, channels[h].name, channels[h].topic));
        for (unsigned long j = 0; j < channels[h].users.size(); j++)
        {
            if (channels[h].users[j].client_fd != users[i].client_fd)
            {
                sender(users[i].client_fd, (Prefix(channels[h].users[j]) + " JOIN " + massage.substr(5, massage.length() - 5) + "\r\n"));
                sender(channels[h].users[j].client_fd, (Prefix(users[i]) + " JOIN " + massage.substr(5, massage.length() - 5) + "\r\n"));
            }
            if (channels[h].users[j]._operator == 1)
                sender(users[i].client_fd, Prefix(channels[h].users[j]) + " MODE " + massage.substr(5, massage.length() - 5) + " +o " + channels[h].users[j].nick + "\r\n");
        }
    }
    else
    {
        sender(users[i].client_fd, (Prefix(users[i]) + " JOIN " + massage.substr(5, massage.length() - 5) + "\r\n"));
        sender(users[i].client_fd, Prefix(users[i]) + " MODE " + massage.substr(5, massage.length() - 5) + " +o " + users[i].nick + "\r\n");
        tmp.operators.push_back(users[i].client_fd);
        channels.push_back(tmp);
        channels[channels.size() - 1].users[channels[channels.size() - 1].users.size() - 1]._operator = 1;
    }
}

void Server::INVITE(std::string massage, int i)
{
    int userflag = 1;
    int isChannel = 1;
    int isOperator = 1;
    unsigned long flag = 0;
    std::string tmp;
    std::string user;
    std::string channel;
    std::istringstream tokenStream(massage);
    std::getline(tokenStream, tmp, ' ');
    std::getline(tokenStream, user, ' ');
    std::getline(tokenStream, channel, ' ');
    if (channel == "" || user == "")
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "INVITE").c_str());
    for (unsigned int a = 0; a < channels.size(); a++)
    {
        if (channels[a].name == channel)
        {
            isChannel = 0;
            for (unsigned int k = 0; k < channels[a].users.size(); k++)
            {
                if (users[i].client_fd == channels[a].users[k].client_fd)
                    break;
                flag++;
            }
            if (flag == channels[a].users.size())
            {
                sender(users[i].client_fd, ERR_NOTONCHANNEL(users[i].hostname, users[i].nick, channel));
                return;
            }
            for (unsigned int k = 0; k < channels[a].operators.size(); k++)
            {
                if (users[i].client_fd == channels[a].operators[k])
                {
                    isOperator = 0;
                    for (unsigned long j = 0; j < users.size(); j++)
                    {
                        if (users[j].nick == user)
                        {
                            for (unsigned long t = 0; t < channels[a].users.size(); t++)
                                if (channels[a].users[t].nick == user)
                                {
                                    sender(users[i].client_fd, ERR_USERONCHANNEL(users[i].hostname, users[i].nick, user, channel));
                                    return;
                                }
                            sender(users[j].client_fd, Prefix(users[i]) + " " + massage + "\r\n");
                            userflag = 0;
                        }
                    }
                }
            }
        }
    }
    if (isChannel)
        sender(users[i].client_fd, ERR_NOSUCHCHANNEL(users[i].hostname, users[i].nick, channel));
    else if (isOperator)
        sender(users[i].client_fd, ERR_CHANOPRIVSNEEDED(users[i].hostname, users[i].nick, channel));
    else if (userflag)
        sender(users[i].client_fd, ERR_NOSUCHNICK(users[i].hostname, users[i].nick, channel));
}

void Server::NICK(std::string massage, int i)
{
    if (massage.length() <= 5)
    {
        sender(users[i].client_fd, ERR_NONICKNAMEGIVEN(users[i].hostname, users[i].nick).c_str());
        return;
    }
    for (unsigned long j = 0; j < users.size(); j++)
    {
        if (users[j].nick == massage.substr(5, massage.length() - 5))
        {
            sender(users[i].client_fd, ERR_NICKNAMEINUSE(users[j].hostname, users[j].nick).c_str());
            return;
        }
    }
    if (users[i].nick_correct == 0)
    {
        std::string tmp = massage.substr(5, massage.length() - 5);
        if (tmp.find(" ") != std::string::npos || tmp == "ADMIN")
        {
            sender(users[i].client_fd, "Error: Invalid nickname (NO SPACE/ADMIN) !\r\n");
            return;
        }
        for (unsigned long k = 0; k < users.size(); k++)
        {
            if (users[k].nick == tmp)
            {
                sender(users[i].client_fd, ERR_NICKNAMEINUSE(users[i].hostname, users[i].nick).c_str());
                return;
            }
        }
        users[i].nick = massage.substr(5, massage.length() - 5);
        sender(users[i].client_fd, Prefix(users[i]) + " NICK " + massage + "\r\n");
        users[i].nick_correct = 1;
    }
    else
    {
        sender(users[i].client_fd, Prefix(users[i]) + " NICK " + massage + "\r\n");
        users[i].nick = massage.substr(5, massage.length() - 5);
    }
}

void Server::PASS(std::string massage, int i)
{
    if (users[i].pass_correct)
        sender(users[i].client_fd, ERR_ALREADYREGISTRED(users[i].hostname, users[i].nick).c_str());
    else if (massage.length() <= 5)
        sender(users[i].client_fd, ERR_NEEDMOREPARAMS(users[i].hostname, users[i].nick, "PASS").c_str());
    else
    {
        if (this->pass != massage.substr(5, massage.length() - 5))
            sender(users[i].client_fd, "Error Wrong password\r\n");
        else
        {
            sender(users[i].client_fd, "Password is correct !\r\n");
            sender(users[i].client_fd, "Please enter your user |COMMAND:USER|\r\n");
            users[i].pass_correct = 1;
        }
    }
}

void Server::USER(ClientInfo &user, std::string massage)
{
    std::string username, hostname, servername, realname, tmp;
    std::istringstream tokenStream(massage);
    if (user.user_correct)
    {
        sender(user.client_fd, ERR_ALREADYREGISTRED(user.hostname, user.nick));
        return;
    }
    try
    {
        std::getline(tokenStream, username, ' ');
        user.username = username;
        std::getline(tokenStream, servername, ' ');
        user.servername = servername;
        std::getline(tokenStream, hostname, ' ');
        user.hostname = hostname;
        std::getline(tokenStream, realname, ' ');
        user.realname = realname;
        std::getline(tokenStream, tmp, ' ');
        if (user.username == "" || user.hostname == "" || user.servername == "" || user.realname == "" || tmp != "")
            throw std::exception();
    }
    catch (const std::exception &e)
    {
        sender(user.client_fd, ERR_NEEDMOREPARAMS(user.hostname, user.nick, "USER"));
        return;
    }
    for (unsigned long j = 0; j < users.size(); j++)
    {
        if (users[j].nick_correct == 1)
        {
            if ((users[j].username == user.username || users[j].hostname == user.hostname || users[j].servername == user.servername || users[j].realname == user.realname) && users[j].client_fd != user.client_fd)
            {
                sender(user.client_fd, ERR_ALREADYREGISTRED(user.hostname, user.nick));
                return;
            }
        }
    }
    if (user.username != "" && user.hostname != "" && user.servername != "" && user.realname != "")
    {
        sender(user.client_fd, "User registered !\r\n");
        sender(user.client_fd, "Please enter your nick |COMMAND:NICK|\r\n");

        user.user_correct = 1;
    }
}

#include "Server.hpp"

void isValedPort(std::string port)
{
    for (unsigned long i = 0; i < port.length(); i++)
        if (!isdigit(port[i]))
            throw std::invalid_argument("Port must be a number");
    if(!(std::stoi(port) > 1024 && std::stoi(port) < 49151))
        throw std::invalid_argument("Port must be between 1024 and 49151");
}

int main(int ac, char **ag)
{ 
    
    if (ac != 3)
        std::cout << "Usage: ./ircserv <port> <pass>" << std::endl;
    else
    {
        try
        {
            isValedPort(ag[1]);
            Server server(ag[1], ag[2]);
            server.start();
        }
        catch(const std::exception& e)
        {
            std::cerr << "Error: " << e.what() << std::endl;
        }
    }
    return (0);
}
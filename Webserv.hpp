#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include "parser/Parser.hpp"
#include "Server/Parsing/Parser.hpp"
#include "Server/Server.hpp"
class Webserv
{
    private:
        Parser data;
    public:
        Webserv(int ac, char **av);
        // ~Webserv();
        // Webserv(const Webserv &obj);
        // Webserv &operator=(const Webserv &obj);
};

#endif
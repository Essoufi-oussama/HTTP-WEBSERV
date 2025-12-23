#include "Parser.hpp"

Server::Server() : port(3000), host("localhost"), cmbs(1024 * 1024), is_cmbs(false), is_listen(false), is_root(false) {}

void  Server::get_port(std::string _port, std::string filename)
{
    size_t simicolon = _port.find(";");
    if (simicolon != std::string::npos)
        _port.erase(_port.begin() + simicolon);
    for (size_t i = 0; i < _port.size(); i++)
    {
        if (!isdigit(_port[i]))
            throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    }
    long t_p =  std::atol(_port.c_str());
    if (t_p < 0 || t_p > 65535)
        throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    port = t_p;
}

static bool check_ip(long ip)
{
    return (ip < 0 || ip > 255);
}

bool check_digit(std::string str)
{
    for (size_t i = 0; i < str.size(); i++)
    {
        if (!isdigit(str[i]))
            return false;
    }
    return true;
}

void Server::get_host(std::string _host, std::string filename)
{
    if (_host.find(".") != std::string::npos)
    {
        std::vector<std::string> tmp;
        split(tmp, _host, ".");
        if (tmp.size() == 3)
        {
            int only_d = 0;
            for (size_t i = 0; i < tmp.size(); i++)
            {
                if (!check_digit(tmp[i]))
                    only_d = 1;
            }
            if (!only_d)
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
            host = _host;
            return;
        }
        else if (tmp.size() > 4 || tmp.size() < 4)
            throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        else
        {
            if (check_ip(std::atol(tmp[0].c_str())) || check_ip(std::atol(tmp[1].c_str())) ||check_ip(std::atol(tmp[2].c_str())) ||check_ip(std::atol(tmp[3].c_str())))
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
            else
            {
                host = _host;
                return;
            }
        }
    }
    host = _host;
}

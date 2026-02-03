#include "Parser.hpp"

Server_data::Server_data() : port("3000"), host("localhost"), cmbs(1024 * 1024), is_cmbs(false), is_listen(false), is_login_route(false), is_login_reder(false) 
{}

Server_data::Server_data(const Server_data &obj)
{
    port = obj.port;
    login_route = obj.login_route;
    login_reder = obj.login_reder;
    is_cmbs = obj.is_cmbs;
    is_listen = obj.is_listen;
    host_port = obj.host_port;
    host = obj.host;
    err_pages = obj.err_pages;
    locations = obj.locations;
    cmbs = obj.cmbs;
    is_cmbs = obj.is_cmbs;
    is_listen = obj.is_listen;
    cgi_exe_path = obj.cgi_exe_path;
    is_login_route = obj.is_login_route;
    is_login_reder = obj.is_login_reder;
}

Server_data& Server_data::operator=(const Server_data& obj)
{
    err_pages = obj.err_pages;
    locations = obj.locations;
    login_route = obj.login_route;
    login_reder = obj.login_reder;
    cmbs = obj.cmbs;
    is_cmbs = obj.is_cmbs;
    is_listen = obj.is_listen;
    cgi_exe_path = obj.cgi_exe_path;
    is_login_route = obj.is_login_route;
    is_login_reder = obj.is_login_reder;
    return *this;
}

void  Server_data::get_port(std::string _port, std::string filename)
{
    for (size_t i = 0; i < _port.size(); i++)
    {
        if (!isdigit(_port[i]))
            throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    }
    long t_p =  std::strtol(_port.c_str(), NULL, 10);
    if (t_p < 1024 || t_p > 65535)
        throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    std::ostringstream ss;
    ss << t_p;
    port = ss.str();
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

static void check_host(std::string _host, std::string filename)
{
    const char specialChars[] = "!@#$%^&*()+=[]{}|\\:;\"'<>,?/";
    int count = 0;
    for (size_t i = 0; i < _host.size(); i++)
    {
        for (size_t j = 0; specialChars[j];j++)
        {
            if (_host[i] == specialChars[j])
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        }
        if (_host[i] == '.')
            count++;
    }
    if (count > 2 && count != 3)
        throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
}

void Server_data::get_host(std::string _host, std::string filename)
{
    check_host(_host, filename);
    if (_host.find(".") != npos)
    {
        if (*_host.begin() == '.' || *(_host.end() - 1) == '.')
            throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        std::vector<std::string> tmp;
        split(tmp, _host, ".");
        if (tmp.size() == 3 || tmp.size() == 2)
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
            size_t n1 = std::strtol(tmp[0].c_str(), NULL, 10);
            size_t n2 = std::strtol(tmp[1].c_str(), NULL, 10);
            size_t n3 = std::strtol(tmp[2].c_str(), NULL, 10);
            size_t n4 = std::strtol(tmp[3].c_str(), NULL, 10);
            if (check_ip(n1) || check_ip(n2) || check_ip(n3) || check_ip(n4))
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
            else
            {
                std::ostringstream ss;
                ss << n1 << "." << n2 << "." << n3 << "." << n4;
                host = ss.str();
                return;
            }
        }
    }
    host = _host;
}

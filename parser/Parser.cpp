#include "Parser.hpp"

void Parser::init(int ac, char **av)
{
    std::string tmp;
    if (ac > 2)
        throw std::runtime_error("Webserv: Too many arguments");
    else if (ac < 2)
        throw std::runtime_error("Webserv: please provide a config file");
    config_file.open(av[1]);
    filename = av[1];
    if (!config_file.is_open())
        throw std::runtime_error("Webserv: failed to open \"" + filename + "\": " + strerror(errno));
    // std::getline(config_file, content, '\0');
    while (std::getline(config_file, tmp))
        lines.push_back(trim(tmp));
    size_t i = 0;
    while ((i < lines.size()) && lines[i].empty())
        i++;
    if (!lines.size() || i >= lines.size())
        throw std::runtime_error("Webserv: empty file or failed to read : " + filename);
}

static bool check_opening(std::vector<std::string>& lines, size_t i)
{
    i++;
    if (i < lines.size())
    {
        std::string tmp = lines[i++];
        while (i < lines.size() && tmp.empty())
            tmp = lines[i++];
        if (i > lines.size() || tmp[0] != '{')
            return 1;
        return 0;
    }
    else
        return 1;
}

void Parser::syntax_check()
{
    std::stack<char> tmp;
    std::string tmp_str;
    for (size_t i = 0; i < lines.size(); i++)
    {
        tmp_str = lines[i];
        if (!tmp_str.empty())
        {
            for (size_t j = 0; j < tmp_str.size(); j++)
            {
                if (tmp_str[j] == '{')
                    tmp.push(tmp_str[j]);
                else if (tmp_str[j] == '}')
                {
                    if (!tmp.size())
                        throw std::runtime_error("Webserv: unexpected \"}\" in " + filename);
                    else
                        tmp.pop();
                }

            }
            if ((*tmp_str.rbegin() != ';' && *tmp_str.rbegin() != '{' && *tmp_str.rbegin() != '}'))
            {
                if (check_opening(lines, i))
                    throw std::runtime_error("Webserv: unexpected end of line, expecting \";\" in " + filename);
            }
        }
    }
    if (tmp.size())
        throw std::runtime_error("Webserv: unexpected end of file, expecting \"}\" in " + filename);
}

static void clean_lines(std::vector<std::string>& lines)
{
    for (size_t i = 0; i < lines.size();)
    {
        if (lines[i].empty())
            lines.erase(lines.begin() + i);
        else
            i++;
    }
}

static size_t get_port(std::string port, std::string filename)
{
    for (size_t i = 0; i < port.size(); i++)
    {
        if (!isdigit(port[i]))
            throw std::runtime_error("Webserv : invalid port in '" + port + "' of the \"listen\" directive in " + filename);
    }
    long t_p =  std::atol(port.c_str());
    if (t_p < 0 || t_p > 65535)
        throw std::runtime_error("Webserv : invalid port in '" + port + "' of the \"listen\" directive in " + filename);
    return t_p;
}

static bool check_ip(long ip)
{
    return (ip < 0 || ip > 255);
}

static std::string get_host(std::string host, std::string filename)
{
    if (host.find(".") != std::string::npos)
    {
        std::vector<std::string> tmp;
        split(tmp, host, ".");
        if (tmp.size() == 2)
            return host;
        else if (tmp.size() > 4)
            throw std::runtime_error("Webserv:  invalid host in '" + host + "' of the \"listen\" directive in " + filename);
        else
        {
            if (check_ip(std::atol(tmp[0].c_str())) || check_ip(std::atol(tmp[1].c_str())) ||check_ip(std::atol(tmp[2].c_str())) ||check_ip(std::atol(tmp[3].c_str())))
                throw std::runtime_error("Webserv:  invalid host in '" + host + "' of the \"listen\" directive in " + filename);
            else
                return host;
        }
    }
    return host;
}

void Parser::server_parse(size_t& i)
{
    server srv;
    if (lines[i] == "{")
        i++;
    while (lines[i].find("}") == std::string::npos)
    {
        std::vector<std::string> tmp;
            size_t simicolon = lines[i].find(";");
        if (simicolon != std::string::npos)
            lines[i].erase(lines[i].begin() + simicolon);
        split(tmp, lines[i], " ");
        for (size_t i = 0; i < tmp.size(); i++)
        {
            if (tmp[i] == "listen")
            {
                if (tmp.size() == 1)
                    throw std::runtime_error("Webserv:  invalid listen directive '" + tmp[i] + "' (expected format: host:port)");
                i++;
                if (i < tmp.size())
                {
                    if (tmp[i].find(":") != std::string::npos)
                    {
                        std::vector<std::string> int_port;
                        split(int_port, tmp[i], ":");
                        if (int_port.size() > 3)
                            throw std::runtime_error("Webserv:  invalid listen directive '" + tmp[i] + "' (expected format: host:port)");
                        else if (int_port.size() == 3)
                        {
                            if (int_port[0] == "https" || int_port[0] == "http")
                                srv.host = get_host(int_port[0] + ":" + int_port[1], filename);
                            else
                                throw std::runtime_error("Webserv:  invalid host in '" + int_port[0] + ":" + int_port[1] + "' of the \"listen\" directive in " + filename);
                            srv.port = get_port(int_port[2], filename);
                        }
                        else
                        {
                            srv.host = get_host(int_port[0], filename);
                            srv.port = get_port(int_port[1], filename);
                        }
                    }
                    else
                        srv.port = get_port(tmp[i], filename);
                }
            }
            else
                throw std::runtime_error("Webserv : unknown directive \"" + tmp[i] + "\" in " + filename);
        }
        i++;
    }
    servers.push_back(srv);
}

void  Parser::parsing()
{
    clean_lines(lines);
    for (size_t i = 0; i < lines.size(); i++)
    {
        // std::cout << lines[i] << std::endl;
        if (lines[i].find("server") == std::string::npos)
            throw std::runtime_error("Webserv : unknown directive " + lines[i] + " in " + filename);
        else
            server_parse(++i);
    }
}

Parser::Parser(int ac, char **av)
{
    init(ac, av);
    syntax_check();
    // clean_lines(lines);
    parsing();
    for (const auto &it : lines)
        std::cout << "[" << it << "]" << std::endl;
    for(const auto &it: servers)
    {
        std::cout << it.host << " || " << it.port << std::endl;
    }
}
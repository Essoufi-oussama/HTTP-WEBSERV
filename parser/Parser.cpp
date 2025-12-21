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

void Parser::server_parse(size_t& i)
{
    Server srv;
    int flag = 0;
    size_t sm_pos = tokens[i].find("{");
    if (sm_pos != std::string::npos && sm_pos == tokens[i].size() - 1)
        flag++;
    if ((i + 1) < tokens.size())
        i++;
    if ((flag == 0 && tokens[i][0] != '{') || (i + 1) > tokens.size())
        throw std::runtime_error("Webserv: directive \"server\" has no opening \"{\" in " + filename);
    if (!flag)
        i++;
    while (i < tokens.size() && tokens[i] != "}")
    {
        if (tokens[i] == "listen")
        {
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (args != 1)
                throw std::runtime_error("Webserv:  invalid listen directive '" + tokens[i] + "' (expected format: host:port)");
            i++;
            if (tokens[i].find(":") != std::string::npos)
            {
                std::vector<std::string> int_port;
                split(int_port, tokens[i], ":");
                if (int_port.size() > 3)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                else if (int_port.size() == 3)
                {
                    if (int_port[0] == "https" || int_port[0] == "http")
                        srv.get_host(int_port[0] + ":" + int_port[1], filename);
                    else
                        throw std::runtime_error("Webserv:  invalid host in '" + int_port[0] + ":" + int_port[1] + "' of the \"listen\" directive in " + filename);
                     srv.get_port(int_port[2], filename);
                }
                else
                {
                    srv.get_host(int_port[0], filename);
                    srv.get_port(int_port[1], filename);
                }
            }
            else
                srv.get_port(tokens[i], filename);
        }
        else if (tokens[i] == "autoindex")
        {
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (args != 1)
                throw std::runtime_error("Webserv:  invalid autoindex directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != std::string::npos)
                state.erase(state.begin() + simicolon);
            if (state != "on" && state != "off")
                throw std::runtime_error("Webserv:  invalid autoindex directive '" + state + "' (expected: on or off)");
            srv.autoindex = (state == "on");
        }
        else if (tokens[i] == ";");
        else if (tokens[i] == "}");
        else
            throw std::runtime_error("Webserv : unknown directive \"" + tokens[i] + "\" in " + filename);
        i++;
    }
    servers.push_back(srv);
}

void  Parser::parsing()
{
    for (size_t i = 0; i < lines.size(); i++)
    {
        std::vector<std::string> tmp;
        if (!lines[i].empty())
        {
            split(tmp, lines[i], " ");
            for (size_t j = 0; j < tmp.size(); j++)
                tokens.push_back(tmp[j]);
        }
    }
    for (const auto& it: tokens)
    {
        std::cout << "[" << it << "]";
    }
    std::cout << std::endl;
    for (size_t i = 0; i < tokens.size(); i++)
    {
        // std::cout << lines[i] << std::endl;
        if (tokens[i] != "server" && tokens[i] != "server{")
            throw std::runtime_error("Webserv : unknown directive " + tokens[i] + " in " + filename);
        else
            server_parse(i);
    }
}

Parser::Parser(int ac, char **av)
{
    init(ac, av);
    syntax_check();
    parsing();
    // for (const auto &it : lines)
    //     std::cout << "[" << it << "]" << std::endl;
    for(const auto &it: servers)
    {
        struct addrinfo hints, *res;
        memset(&hints, 0, sizeof hints);
        hints.ai_flags = 0;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;

        std::cout << getaddrinfo(it.host.c_str(), NULL, &hints, &res) << std::endl;
        std::cout << it.host << " || " << it.port << " autoindex: " << it.autoindex << std::endl;
    }
}
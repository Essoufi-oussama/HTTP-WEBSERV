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

void Parser::server_parse(std::vector<std::string>& lines, std::vector<std::string>& tmp, size_t& i)
{
    server srv;
    while (lines[i].find("}") == std::string::npos)
    {
        for (size_t i = 0; i < tmp.size(); i++)
        {
            if (tmp[i] == "listen")
            {
                i++;
                if (i < tmp.size())
                {
                    if (tmp[i].find(":") != std::string::npos)
                    {
                        std::vector<std::string> int_port;
                        split(int_port, tmp[i], ":");
                        if (int_port.size() > 2)
                            throw std::runtime_error("Webserv:  invalid listen directive '" + tmp[i] + "' (expected format: host:port)");
                        else
                        {
                            srv.host = int_port[0];
                        }
                    }
                    else
                    {
                        for (int j = 0; j < tmp[j].size(); j++)
                        {
                            if (!isdigit(tmp[i][j]))
                                throw std::runtime_error("Webserv: invalid port in "+ filename);
                        }
                        long t_p =  std::atol(tmp[i].c_str());
                    }
                }
            }
        }
        i++;
        split(tmp, lines[i], " ");
    }
}

void  Parser::parsing()
{
    (void)lines;
    // nginx: [emerg] unknown directive "tss" in /home/ihamani/nginx/nginx.conf:37
    clean_lines(lines);
    for (const auto &it : lines)
        std::cout << "[" << it << "]" << std::endl;
    for (size_t i = 0; i < lines.size(); i++)
    {
        // std::cout << lines[i] << std::endl;
        std::vector<std::string> tmp;
        split(tmp, lines[i], " ");
        if (tmp[0].find("server") == std::string::npos)
            throw std::runtime_error("Webserv : unknown directive " + tmp[0] + " in " + filename);
        else
            server_parse(lines, tmp ,i);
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
}
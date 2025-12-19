#include "Parser.hpp"

static void init(int ac, char **av, std::ifstream& file, std::vector<std::string>&lines)
{
    std::string tmp;
    if (ac > 2)
    {
        std::cerr << "Webserv: Too many arguments" << std::endl;
        exit(1);
    }
    else if (ac < 2)
    {
        std::cerr << "Webserv: please provide a config file" << std::endl;
        exit(1);
    }
    file.open(av[1]);
    if (!file.is_open())
    {
        std::cerr << "Webserv: failed to open " << av[1] << ": "<< strerror(errno) << std::endl;
        exit(1);
    }
    // std::getline(file, content, '\0');
    while (std::getline(file, tmp))
        lines.push_back(trim(tmp));
    size_t i = 0;
    while ((i < lines.size()) && lines[i].empty())
        i++;
    if (!lines.size() || i >= lines.size())
    {
        std::cerr << "Webserv: empty file or failed to read : " << av[1] << std::endl;
        exit(1);
    }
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

static void syntax_check(std::vector<std::string> &lines, char *file_name)
{
    std::stack<char> tmp;
    std::string tmp_str;
    for (size_t i = 0; i < lines.size(); i++)
    {
        tmp_str = lines[i];
        if (!tmp_str.empty() && tmp_str[0] != '#')
        {
            for (size_t j = 0; j < tmp_str.size(); j++)
            {
                if (tmp_str[j] == '{')
                    tmp.push(tmp_str[j]);
                else if (tmp_str[j] == '}')
                {
                    if (!tmp.size())
                    {
                        std::cerr << "Webserv: unexpected \"}\" in " << file_name << ":" << i << std::endl;
                        exit(1);
                    }
                    else
                        tmp.pop();
                }

            }
            if ((*tmp_str.rbegin() != ';' && *tmp_str.rbegin() != '{' && *tmp_str.rbegin() != '}'))
            {
                if (check_opening(lines, i))
                {
                    std::cerr << "Webserv: unexpected end of line, expecting \";\" in " << file_name << ":" << i + 1 << std::endl;
                    exit(1);
                }
            }
        }
    }
    if (tmp.size())
    {
        std::cerr << "Webserv: unexpected end of file, expecting \"}\" in " << file_name << ":" << lines.size() << std::endl;
        exit(1);
    }
}

static void parsing(std::vector<std::string>& lines)
{
    for (int i = 0; i < lines.size(); i++)
    {
        
    }
}

Parser::Parser(int ac, char **av)
{
    init(ac, av, config_file, lines);
    syntax_check(lines, av[1]);
    parsing(lines);
    for (const auto &it : lines)
        std::cout << "[" << it << "]" << std::endl;
}
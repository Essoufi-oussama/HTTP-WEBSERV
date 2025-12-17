#include "Parser.hpp"

static void init(int ac, char **av, std::ifstream& file , std::vector<std::string>& lines)
{
    std::string content;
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
    while (std::getline(file, content))
        lines.push_back(content);
}

static void syntax_check(std::vector<std::string> &lines, char *file_name)
{
    std::stack<char> tmp;
    for (size_t i = 0; i < lines.size(); i++)
    {
            for (size_t j = 0; j < lines[i].size(); j++)
            {
                if (lines[i][j] == '{')
                    tmp.push(lines[i][j]);
                else if (lines[i][j] == '}')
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
            std::cout << *lines[i].rbegin() << "||" << lines[i] << std::endl;
            if (*lines[i].rbegin() != ':' && *lines[i].rbegin() != '{' && *lines[i].rbegin() != '}')
            {
                std::cerr << "Webserv: unexpected end of line, expecting \";\" in " << file_name << std::endl;
                exit(1);
            }
    }
    if (tmp.size())
    {
        std::cerr << "Webserv: unexpected end of file, expecting \"}\" in " << file_name << std::endl;
        exit(1);
    }
}

Parser::Parser(int ac, char **av)
{
    init(ac, av, config_file, lines);
    // for (const auto& it: lines)
    //     std::cout << "[" << it << "]" << std::endl;
    syntax_check(lines, av[1]);
}
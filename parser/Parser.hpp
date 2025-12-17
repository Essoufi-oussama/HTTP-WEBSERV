#ifndef PARSER_HPP
#define PARSER_HPP

#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <cstring>
#include <stack>

class Parser
{
    private:
        std::string content;
        std::vector<std::string> servers;
        std::ifstream config_file;
        std::vector<std::string> lines;
    public:
        Parser(int ac, char **argv);
        // ~Parser();
        // Parser(const Parser& obj);
        // Parser &operator=(const Parser &obj);
};

std::vector<std::string> split(std::string &content);
std::string trim(std::string &str);

#endif
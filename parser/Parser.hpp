#ifndef PARSER_HPP
#define PARSER_HPP

#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <cstring>
#include <stack>
#include <map>

enum methods
{
    GET,
    POST,
    DELET
};

class server
{
    public:
        std::string port;
        std::string interface;
        std::map<int, std::string> err_pages;
        std::vector<methods> accpeted_methods;
        std::string reder;
        
};

class Parser
{
    private:
        std::string content;
        std::ifstream config_file;
        std::vector<std::string> lines;
        std::vector<server> servers;
    public:
        Parser(int ac, char **argv);
        // ~Parser();
        // Parser(const Parser& obj);
        // Parser &operator=(const Parser &obj);
        // void parsing(std::vector<std::string> &lines);
};

void split(std::vector<std::string> &lines, std::string &content, std::string sep);
std::string trim(std::string &str);

#endif
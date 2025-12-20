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
        size_t port;
        std::string host;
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
        std::string filename;
        void parsing();
        void server_parse(std::vector<std::string> &lines, std::vector<std::string> &tmp, size_t &i);
        void syntax_check();
        void init(int ac, char **av);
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
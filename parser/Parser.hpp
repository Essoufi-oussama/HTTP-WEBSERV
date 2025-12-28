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
#include <algorithm>
#include <sstream>
#include <set>

#define npos std::string::npos

enum methods
{
    GET,
    POST,
    DELETE
};
//handle duplicated location
class Location
{
    public:
        std::string path;
        std::vector<std::string> index;
        std::pair<int, std::string> reder;
        std::string root;
        bool autoindex;
        bool cgi;
        std::vector<methods> accpeted_methods;
        bool is_index;
        bool is_reder;
        bool is_autoindex;
        bool is_methods;
        bool is_root;
        bool is_return;
        bool is_cgi;
        Location();
        void add_method(std::string method);
        void add_path(std::string _path);
};

class Server
{
    private:
        std::string err_page(size_t err_code, std::string message);

    public:
        size_t port;
        std::string host;
        std::string root;
        std::map<size_t, std::string> err_pages;
        std::map<std::string, Location> locations;
        size_t cmbs;
        bool is_cmbs;
        bool is_listen;
        bool is_root;
        Server();
        void get_port(std::string port, std::string filename);
        void get_host(std::string host, std::string filename);
};

class Parser
{
    private:
        std::string content;
        std::ifstream config_file;
        std::vector<std::string> lines;
        std::string filename;
        std::set<std::string> host_port;
        void parsing();
        void server_parse(size_t &i);
        void syntax_check();
        void init(int ac, char **av);
        std::vector<std::string> tokens;
        void add_location(Server &srv,size_t& i);
        void check_size(Server& srv, std::string);

    public:
        std::vector<Server> servers;
        Parser(int ac, char **argv);
        // ~Parser();
        // Parser(const Parser& obj);
        // Parser &operator=(const Parser &obj);
        // void parsing(std::vector<std::string> &lines);
};

void split(std::vector<std::string> &lines, std::string &content, std::string sep);
std::string trim(std::string &str);
bool check_digit(std::string str);
void split_ws(std::vector<std::string> &lines, std::string &content);
void check_quotes(std::string str);

#endif
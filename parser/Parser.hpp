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
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <algorithm>

enum methods
{
    GET,
    POST,
    DELETE
};

class Location
{
    public:
        std::string path;
        std::vector<std::string> index;
        std::string reder;
        std::string root;
        bool autoindex;
        std::vector<methods> accpeted_methods;
        bool is_index;
        bool is_reder;
        bool is_autoindex;
        bool is_methods;
        bool is_root;
        Location();
        void add_method(std::string method);
        void add_path(std::string _path);
};

class Server
{
    public:
        size_t port;
        std::string host;
        std::string root;
        std::map<int, std::string> err_pages;
        std::map<std::string, Location> locations;
        bool is_listen;
        bool is_location;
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
        std::vector<Server> servers;
        std::string filename;
        void parsing();
        void server_parse(size_t &i);
        void syntax_check();
        void init(int ac, char **av);
        std::vector<std::string> tokens;
        void add_location(Server &srv,size_t& i);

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
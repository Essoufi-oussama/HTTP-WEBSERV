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

class Location
{
    public:
        std::string path;
        std::vector<std::string> index;
        std::pair<int, std::string> reder;
        std::string root;
        bool autoindex;
        bool cgi;
        bool upload;
        bool login;
        std::string upload_location;
        std::vector<std::string> accpeted_methods;
        std::vector<std::string> allowed_exe;
        bool is_index;
        bool is_autoindex;
        bool is_methods;
        bool is_root;
        bool is_return;
        bool is_cgi;
        bool is_upload;
        bool is_upload_location;
        bool is_allowed_exe;
        bool is_login;
        Location();
        void add_method(std::string method);
        void add_path(std::string _path);
};

class Server_data
{
    public:
        std::string port;
        std::string host;
        std::string login_route;
        std::map<std::string, std::string> cgi_exe_path;
        std::vector<std::string> host_port;
        std::map<size_t, std::string> err_pages;
        std::map<std::string, Location> locations;
        size_t cmbs;
        bool is_cmbs;
        bool is_listen;
        bool is_login_route;
        Server_data();
        Server_data(const Server_data &obj);
        Server_data &operator=(const Server_data &obj);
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
        void add_location(Server_data &srv,size_t& i);
        void check_size(Server_data& srv, std::string);
        void listen(Server_data &srv, size_t &i);
        void login_route(Server_data &srv, size_t &i);
        void cmbs(Server_data &srv, size_t &i);
        void err_p(Server_data &srv, size_t &i);
        void autoindex(Location& loc, size_t &i);
        void allowed_m(Location& loc, size_t &i);
        void index(Location& loc, size_t &i);
        void root(Location& loc, size_t &i);
        void return_d(Location& loc, size_t &i);
        void cgi(Location& loc, size_t &i);
        void upload(Location& loc, size_t &i);
        void upload_location(Location& loc, size_t &i);
        void allowed_exe(Location& loc, size_t &i);
        void login(Location &loc, size_t &i);

    public:
        std::vector<Server_data> servers;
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
void classic_split(std::vector<std::string> &lines, std::string &content, std::string sep);

#endif
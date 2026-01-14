#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include "parser/Parser.hpp"
#include "Server/Parsing/Parser.hpp"
#include "Server/Server.hpp"

typedef std::string str;

class Webserv
{
    private:
        Parser data;
    public:
        Webserv(int ac, char **av);
        // ~Webserv();
        // Webserv(const Webserv &obj);
        // Webserv &operator=(const Webserv &obj);
};

class Server
{
    public:
        Server();
        Server(std::vector<Server_data>& server_configs);
        ~Server();
        void run(); 
    private:
        int epoll_fd;
        ClientDataMap client_map;
        ServerMap server_map;
        void add_new_connection(int fd);
        void client_read(int fd, ClientData& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd, ClientDataMap& map);
        void read_events(int fd);
        void write_events(int fd);
		Location *check_location(int fd);
		void disconnect_events(int fd);
        int cgi(int fd);
};

#endif
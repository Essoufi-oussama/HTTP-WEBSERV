#pragma once
#include <map>
#include <iostream>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <cstring>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <vector>
#include <sys/epoll.h>
#include <ctype.h>
#include <algorithm>
#define BACKLOG 4096
#define MAX_EVENTS 256
#define BUFFER_SIZE 512
#define MAX_HEADER_LENGTH 8000
#define MAX_HEADERS_LENGTH 32000
#define MAX_CLIENTS_AT_TIME 30

typedef std::map<std::string, std::string> StringMap;
class Server_data;
struct Data
{
    Data() : server_fd(-1), read_buffer(""), write_buffer(""), bytes_sent(0), parsed_offset (0), content_length(0), end_headers_found (false), headers_done(false), keep_alive(false)  {};
    void reset() {
        write_buffer.clear();
        content_length = 0;
        bytes_sent = 0;
        parsed_offset = 0;
        end_headers_found = false;
        keep_alive = false;
        headers_done = false;
        headers.clear();
    };
    int server_fd;
    std::string read_buffer;
    std::string write_buffer;
    std::string request;
    std::string method;
    StringMap headers;
    size_t bytes_sent;
    size_t parsed_offset;
    int content_length;
    bool end_headers_found;
    bool headers_done;
    bool keep_alive;
};

typedef std::map<int, Data> DataMap;
typedef std::map<int, Server_data> ServerMap;

class Server
{
    public:
        Server();
        Server(std::vector<Server_data>& server_configs);
        ~Server();
        void run(); 
    private:
        int epoll_fd;
        DataMap client_map;
        ServerMap server_map;
        void add_new_connection(int fd);
        void client_read(int fd, Data& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd, DataMap& map);
        void read_events(int fd);
        void disconnect_events(int fd);
};

#pragma once
#include <cerrno> 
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

struct Data
{
    Data() :  read_buffer(""), write_buffer(""), bytes_sent(0), parsed_offset (0), content_length(0), end_headers_found (false), headers_done(false), keep_alive(false)  {};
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
    std::string read_buffer;
    std::string write_buffer;
    std::string request;
    StringMap headers;
    size_t bytes_sent;
    size_t parsed_offset;
    int content_length;
    bool end_headers_found;
    bool headers_done;
    bool keep_alive;
};

typedef std::map<int, Data> DataMap;

class Server
{
    public:
        Server();
        ~Server();
        void run(); 
    private:
        int server_socket;
        int epoll_fd;
        DataMap client_map;
        void add_new_connection();
        void client_read(int fd, Data& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd, DataMap& map);
        void read_events(int fd);
        void disconnect_events(int fd);
};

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

enum upload_state
{
    LOOKING_BOUNDARY,
    PARSING_HEADERS,
    STREAMING,
    DONE
};

struct UploadHandler
{
    UploadHandler() : boundary(""), bytes_received(0), getbytes(false), break_loop(false) {}
    upload_state state;
    std::string boundary;
    size_t bytes_received;
    std::string curr_filename;
    std::vector <std::string> filenames;
    StringMap headers;
    bool first_boundary;
    size_t max_body_size;
    bool getbytes;
    bool break_loop;
};

struct ClientData
{
    ClientData() : server_fd(-1), read_buffer(""), write_buffer(""), bytes_sent(0), parsed_offset (0), content_length(0), end_headers_found (false), headers_done(false), keep_alive(false), is_upload(false), is_cgi(false)  {};
    int server_fd;
    std::string read_buffer;
    std::string write_buffer;
    std::string request;
    std::string method;
    StringMap headers;
    UploadHandler upload;
    size_t bytes_sent;
    size_t parsed_offset;
    size_t content_length;
    bool end_headers_found;
    bool headers_done;
    bool keep_alive;
    bool is_upload;
    bool is_cgi;
};

typedef std::map<int, ClientData> ClientDataMap;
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
        ClientDataMap client_map;
        ServerMap server_map;
        void add_new_connection(int fd);
        void client_read(int fd, ClientData& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd, ClientDataMap& map);
        void read_events(int fd);
        void disconnect_events(int fd);
};

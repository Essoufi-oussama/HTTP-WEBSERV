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
#include <sys/wait.h>
#include <signal.h>
#define BACKLOG 4096
#define MAX_EVENTS 256
#define BUFFER_SIZE 65536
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
    UploadHandler() : boundary(""), bytes_received(0), curr_file(-1), getbytes(false) {}
    upload_state state;
    std::string boundary;
    size_t bytes_received;
    int curr_file;
    std::vector <std::string> filenames;
    StringMap headers;
    bool first_boundary;
    bool getbytes;
};


struct cgiData
{
    cgiData() : pid(-1), read_fd(-1), cgi_fd(-1), cgi_run(false), cgi_filename(""), first(false){}
    std::string req_cgi_file;
    std::string query;
    int pid;
    int read_fd;
    int cgi_fd;
    bool cgi_run;
    std::string cgi_filename;
    bool first;
};

struct ClientData
{
    ClientData() : server_fd(-1), read_buffer(""), write_buffer(""), bytes_sent(0), bytes_received(0), parsed_offset (0), content_length(0), end_headers_found (false), headers_done(false), keep_alive(false), is_upload(false), is_cgi(false)  {};
    int server_fd;
    std::string read_buffer;
    std::string write_buffer;
    std::string path;
    std::string method;
    cgiData cgi_data;
    StringMap headers;
    UploadHandler upload;
    size_t bytes_sent;
    size_t bytes_received;
    size_t parsed_offset;
    size_t content_length;
    size_t max_body_size;
    bool end_headers_found;
    bool headers_done;
    bool keep_alive;
    bool is_upload;
    bool is_cgi;
};

typedef std::map<int, ClientData> ClientDataMap;
typedef std::map<int, Server_data> ServerMap;
void trigger_alarm();
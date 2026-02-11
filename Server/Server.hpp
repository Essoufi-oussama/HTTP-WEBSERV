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
#include <vector>
#include <sys/epoll.h>
#include <ctype.h>
#include <algorithm>
#include <sys/wait.h>
#include <signal.h>
#include <ctime>
#include <bitset>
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

enum  chunk_state
{
    EXTRACTING_SIZE,
    EXTRACTING_DATA,
    CHUNKING_DONE
};

struct UploadHandler
{
    UploadHandler() : boundary(""),   end_boundary(""), upload_path(""), curr_file(-1), is_name_field(false), is_octet_stream(false) {}
    upload_state state;
    std::string boundary;
    std::string end_boundary;
    std::string upload_path;
    int curr_file;
    std::vector <std::string> filenames;
    StringMap headers;
    bool is_name_field;
    bool  is_octet_stream;
};

struct cgiData
{
    cgiData() : pid(-1), read_fd(-1), cgi_fd(-1), cgi_run(false), cgi_filename(""), cache(-1), first(false){}
    std::string req_cgi_file;
    std::string query;
    int pid;
    int read_fd;
    int cgi_fd;
    bool cgi_run;
    std::string cgi_output;
    std::string headers;
    std::string cgi_filename;
    std::string path_info;
    int cache;
    bool first;
};

struct  requestParserData
{
    requestParserData() :  read_buffer(""),  chunk_buffer(""), bytes_received(0), chunk_bytes(0),  parsed_offset(0),  content_length(0), state(EXTRACTING_SIZE), chunk_size(-1), end_headers_found(false), headers_done(false), is_chunked(false) ,   is_upload(false),  post_initialised(false),  body_done(false), session_body(false) {};
    std::string read_buffer;
    std::string chunk_buffer;
    ssize_t bytes_received;
    ssize_t chunk_bytes;
    size_t  parsed_offset;
    ssize_t  content_length;
    ssize_t max_body_size;
    chunk_state state;
    int  chunk_size;
    bool end_headers_found;
    bool  headers_done;
    bool  is_chunked;
    bool is_upload;
    bool post_initialised;
    bool break_chunk_loop;
    bool complete_request;
    bool  body_done;
    bool  session_body;
};

struct ClientData
{
    ClientData() : server_fd(-1), write_buffer(""), last_activity(std::time(NULL)),keep_alive(false), is_cgi(false), cgi_finish(false)  {std::memset(&client_addr, 0, sizeof(client_addr));};
    int server_fd;
    std::string write_buffer;
    std::string path;
    std::string method;
    std::time_t last_activity; // <----- update evey time i write
    cgiData cgi_data;
    StringMap headers;
    UploadHandler upload;
    requestParserData req_data;
    sockaddr_in client_addr;
    bool keep_alive;
    bool is_cgi;
    bool cgi_finish;
};

typedef std::map<int, ClientData> ClientDataMap;
typedef std::map<int, Server_data> ServerMap;

bool check_nph(std::string file);
void trigger_alarm();
bool handle_post_request(ClientData& client_data);
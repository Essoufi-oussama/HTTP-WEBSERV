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

std::string error_page(size_t err_code, std::string message)
{
    std::ostringstream ss;
    ss << err_code;
    std::string code_str = ss.str();
    
    std::string html = "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "    <meta charset=\"UTF-8\">\n"
        "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
        "    <title>" + code_str + " - Error</title>\n"
        "    <style>\n"
        "        * {\n"
        "            margin: 0;\n"
        "            padding: 0;\n"
        "        }\n"
        "        body {\n"
        "            min-height:  100vh;\n"
        "            background-color: #222831;\n"
        "            display: flex;\n"
        "            justify-content: center;\n"
        "            align-items: center;\n"
        "            overflow: hidden;\n"
        "        }\n"
        "        .container {\n"
        "            text-align: center;\n"
        "        }\n"
        "        h1 {\n"
        "            font-family: 'Courier New', Courier, monospace;\n"
        "            font-size: 72px;\n"
        "            color: aliceblue;\n"
        "            margin: 10px 0;\n"
        "        }\n"
        "        .error-code {\n"
        "            font-size: 120px;\n"
        "        }\n"
        "    </style>\n"
        "</head>\n"
        "<body>\n"
        "    <div class=\"container\">\n"
        "        <h1 class=\"error-code\">" + code_str + "</h1>\n"
        "        <h1>" + message + "</h1>\n"
        "    </div>\n"
        "</body>\n"
        "</html>";
    
    return html;
}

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
    UploadHandler() : boundary(""), bytes_received(0), curr_file(-1), getbytes(false), break_loop(false) {}
    upload_state state;
    std::string boundary;
    size_t bytes_received;
    int curr_file;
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
    std::string path;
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


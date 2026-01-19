#include "Parser.hpp"
#include "../../Webserv.hpp"

bool    valid_cgi_extension(std::string& path, Location *loc, Server_data& srv, ClientData& client)
{
    std::vector<std::string> allowed_extensions;

    if (loc->allowed_exe.empty())
    {
        for (std::map<str, str>::iterator it = srv.cgi_exe_path.begin(); it != srv.cgi_exe_path.end(); it++)
            allowed_extensions.push_back(it->first);
    }
    else
        allowed_extensions = loc->allowed_exe;

    size_t dot_location = path.find_last_of('.');
    if (dot_location == npos)
        return false;
    std::string extension;
    size_t query_loc = path.find('?');
    size_t slash = path.find_last_of('/');
    while (query_loc != npos && query_loc < slash)
        query_loc = path.find('?', query_loc + 1);
    if (query_loc == npos)
        extension = path.substr(dot_location);
    else
        extension = path.substr(dot_location, query_loc - dot_location);
    if (std::find(allowed_extensions.begin(), allowed_extensions.end(), extension) == allowed_extensions.end())
        return false;
    if (query_loc != npos)
    {
        client.query = path.substr(query_loc + 1);
        path.erase(query_loc, client.query.size() + 1);
    }
    return true;
}

void Server::valid_method(ClientData& data)
{
    std::string& method = data.method;
    std::vector<std::string> valid = {"GET", "POST", "DELETE"};
    if(std::find(valid.begin(), valid.end(), method) == valid.end())
    {
        throw 400;
    }
    
    Location* location = check_location(data.server_fd, data.path);
    if (location == NULL)
    {
        throw 400;
    }
	data.is_cgi = location->is_cgi && valid_cgi_extension(data.path, location, server_map[data.server_fd], data);
	if(location->is_return)
		return ;
    if(std::find(location->accpeted_methods.begin(), location->accpeted_methods.end(), method) == location->accpeted_methods.end())
        throw 400;
}

void check_version(const std::string& version)
{
    // need to check with version that is malformed
    static const char* valid_versions[] = {
        "HTTP/1.0",
        "HTTP/1.1"
    };

    for (int i = 0; i < 2; ++i)
    {
        size_t len = std::strlen(valid_versions[i]);

        if (version.compare(0, len, valid_versions[i]) == 0 && version[len] == '\r' && version[len + 1] == '\n')
        {
            return;
        }
    }
    throw 505; 
}

void Server::valid_request_line(const std::string& buffer, size_t& headers_start, ClientData& data)
{
    std::string::size_type method_end = buffer.find(' ');
    if (method_end == npos)
            throw 400;
    std::string::size_type path_pos = buffer.find(' ', method_end + 1);
    if (path_pos == npos)
        throw 400;
    int version_end = buffer.find("\r\n", path_pos + 1) ;
    headers_start = version_end + 2;
    data.method = buffer.substr(0, method_end); 
    data.path = buffer.substr(method_end + 1, path_pos - method_end - 1);
    valid_method(data);
    check_version(buffer.c_str() + path_pos + 1);
}

size_t extract_content_length(const std::string& content_length)
{
    size_t i = 0;
    if (content_length[0] == ' ')
        i++;
    for (; i < content_length.length(); i++)
    {
        if (!std::isdigit((unsigned char)content_length[i]))
            throw 400; //invalid header
    }
    std::cout << content_length << '\n';
    return std::atol(content_length.c_str());
}

bool unique_header(const std::string& key)
{
    return (
        key == "host" ||
        key == "content-length" ||
        key == "authorization" ||
        key == "proxy-authorization" ||
        key == "content-type" ||
        key == "expect" ||
        key == "upgrade" ||
        key == "connection"
    );
}

char to_lower(char c)
{
    return std::tolower(static_cast<unsigned char>(c));
}

void check_header(const std::string& header, size_t& headers_length, StringMap& headers)
{
    size_t line_end = header.find("\r\n");
    headers_length += line_end;
    if (line_end > MAX_HEADER_LENGTH)
        throw 400;
    if (headers_length > MAX_HEADERS_LENGTH)
        throw 400;

    size_t semicolon_pos = header.find(':');
    if (semicolon_pos == 0 || semicolon_pos == npos || semicolon_pos > line_end)
        throw 400;
    // check-validity
    for (size_t i = 0; i < semicolon_pos; i++)
    {
        if (std::isspace(header[i]))
            throw 400;
    }
    for (size_t i = semicolon_pos; i < line_end; i++)
    {
        if ((header[i] < 32 && header[i] != 9) || header[i] == 127) // contol char
            throw 400;
    }
    std::string key = header.substr(0, semicolon_pos);
    std::string value = header.substr(semicolon_pos + 1, line_end - semicolon_pos - 1);
    std::transform(key.begin(), key.end(), key.begin(), to_lower);
    if (headers.find(key) == headers.end())
        headers[key] = value;
    else
    {
        if (unique_header(key))
            throw 400;
        headers[key] += (", " + value);
    }    
}

int  validate_headers(size_t headers_start, ClientData& data)
{
    size_t end_pos = data.parsed_offset;
    std::string& headers = data.read_buffer;
    size_t line_end = headers_start;
    size_t headers_length = 0;

    while(line_end < end_pos)
    {
        size_t previous = line_end;
        line_end = headers.find("\r\n", previous);
        if (line_end == npos)
            break;
        check_header(headers.c_str() + previous, headers_length, data.headers);
        line_end += 2;
    }

    StringMap& elements = data.headers;
    if (elements.find("host") == elements.end())
        throw 400;
    if(data.method == "POST" || data.is_cgi)
    {
        if (elements.find("content-length") == elements.end())
        {
            if (data.is_cgi && data.method != "POST")
                return 0;
            throw 411;
        }
        return (extract_content_length(elements["content-length"]));
    }
    return (0);
}

bool Server::feed(ClientData& data)
{
    if (data.headers_done) // just added check later
        return true ;
    std::string& buffer = data.read_buffer;
    if (!data.end_headers_found)
    {
        size_t start_index = (data.parsed_offset > 3) ? data.parsed_offset - 3 : 0;//maybe crlf is split between
        size_t tmp = buffer.find("\r\n\r\n", start_index);
        if (tmp == npos)
        {
            if (buffer.size() > MAX_HEADERS_LENGTH)
                throw 431 ;
            data.parsed_offset = (buffer.size() > 3) ? buffer.size() - 3 : 0;
            return false;
        }
        else
        {
            data.parsed_offset = tmp;
            data.end_headers_found = true;
        }
    }
    size_t line_start (0);
    if ( buffer.size() >= 2 && buffer[0] == '\r' && buffer[1] == '\n')
        line_start = 2;
    size_t headers_start;
    valid_request_line(buffer.c_str() + line_start, headers_start, data);
    data.content_length = validate_headers(headers_start, data);
    if (data.content_length > data.max_body_size)
        throw 400;
    data.headers_done = true;
    data.read_buffer.erase(0, data.parsed_offset + 4);
    data.keep_alive = data.headers.find("connection") != data.headers.end() && data.headers["connection"].find("Keep-Alive") != npos ;
    return true;
}


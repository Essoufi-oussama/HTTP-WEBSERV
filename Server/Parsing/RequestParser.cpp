#include "Parser.hpp"
#include "../../Webserv.hpp"

void check_dot(std::string path)
{
    std::vector<std::string> tmp;
    split(tmp, path, "/");
    for (size_t i = 0; i < tmp.size(); i++)
    {
        if (tmp[i] == "..")
            throw 403;
    }
}

bool    valid_cgi_extension(std::string& path, Location *loc, Server_data& srv, ClientData& client)
{
    std::vector<std::string> allowed_extensions;
    std::string extension;
    size_t info_slash = npos;

    if (path.find("//") != npos)
	{
        throw 400;
	}
	check_dot(path);
    if (loc->allowed_exe.empty())
    {
        for (StringMap::iterator it = srv.cgi_exe_path.begin(); it != srv.cgi_exe_path.end(); it++)
            allowed_extensions.push_back(it->first);
    }
    else
        allowed_extensions = loc->allowed_exe;
    size_t dot_location = path.find_last_of('.');
    if (dot_location == npos)
        return false;
    size_t query_loc = path.find('?');
    size_t slash = path.find_last_of('/');
    while (query_loc != npos && query_loc < slash)
        query_loc = path.find('?', query_loc + 1);
    if (slash > dot_location)
    {
        slash = path.find_last_of("/", dot_location);
        info_slash = path.find("/", dot_location);
    }
    if (query_loc == npos)
    {
        if (info_slash != npos)
        {
            client.cgi_data.path_info = path.substr(info_slash);
            path.erase(info_slash, client.cgi_data.path_info.size() + 1);
        }
        extension = path.substr(dot_location);
    }
    else
    {
        if (info_slash != npos)
            extension = path.substr(dot_location, info_slash - dot_location);
        else
            extension = path.substr(dot_location, query_loc - dot_location);
    }
    if (std::find(allowed_extensions.begin(), allowed_extensions.end(), extension) == allowed_extensions.end())
        return false;
    if (query_loc != npos)
    {
        client.cgi_data.query = path.substr(query_loc + 1);
        path.erase(query_loc, client.cgi_data.query.size() + 1);
        if (info_slash != npos)
        {
            client.cgi_data.path_info = path.substr(info_slash);
            path.erase(info_slash, client.cgi_data.path_info.size() + 1);
        }
    }
    return true;
}

void Server::valid_method(ClientData& data)
{
    std::string& method = data.method;
    std::vector<std::string> valid = {"GET", "POST", "DELETE"};
    if(std::find(valid.begin(), valid.end(), method) == valid.end())
        throw 405;
    Location* location = check_location(data.server_fd, data.path);
    if (location == NULL)
    {
        throw 404;
    }
	data.is_cgi = location->is_cgi && valid_cgi_extension(data.path, location, server_map[data.server_fd], data);
    if(std::find(location->accpeted_methods.begin(), location->accpeted_methods.end(), method) == location->accpeted_methods.end())
        throw 405;
}

void check_version(const std::string& version)
{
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
    
    if (!content_length.size())
        throw 400;
    for (size_t i = 0; i < content_length.length(); i++)
    {
        if (!std::isdigit((unsigned char)content_length[i]))
            throw 400;
    }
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
        key == "upgrade"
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
        unsigned char c = static_cast<unsigned char>(header[i]);
        if (std::isspace(c))
            throw 400;
    }
    for (size_t i = semicolon_pos; i < line_end; i++)
    {
        unsigned char c = static_cast<unsigned char>(header[i]);
        if ((c < 32 && c!= 9) || c == 127) // contol char
            throw 400;
    }
    std::string key = header.substr(0, semicolon_pos);
    std::string value = header.substr(semicolon_pos + 1, line_end - semicolon_pos - 1);
    value = trim(value);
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

ssize_t  validate_headers(size_t headers_start, ClientData& data, Server_data& server)
{
    size_t end_pos = data.req_data.parsed_offset;
    std::string& headers = data.req_data.read_buffer;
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
    if (elements.find("host") != elements.end()) //http 1.0 host not mandatory
    {
        std::string& host = elements["host"];
        if (host != server.host &&  server.host != "0.0.0.0")
            throw 404;
    }
    StringMap::iterator transfer_encoding = elements.find("transfer-encoding");
    if (transfer_encoding != elements.end())
    {
        std::string& str  = transfer_encoding->second;
        std::transform(str.begin(),  str.end(),  str.begin(), to_lower);
        std::vector<std::string> elements;
        split(elements, str, ",");
        for (size_t i = 0 ; i <elements.size(); i++)
        {
            if (trim(elements[i]) == "chunked")
            {
                data.req_data.is_chunked = true;
                break;
            }
        }
    }
    if(data.method == "POST" || data.is_cgi)
    {
        if (data.req_data.is_chunked)
            return  0;
        if (elements.find("content-length") == elements.end())
        {
            if (data.is_cgi && data.method != "POST")
                return 0;
            throw 400;
        }
        return (extract_content_length(elements["content-length"]));
    }
    return (0);
}

bool Server::feed(ClientData& data)
{
    if (data.req_data.headers_done)
        return true ;
    std::string& buffer = data.req_data.read_buffer;
    if (!data.req_data.end_headers_found)
    {
        size_t start_index = (data.req_data.parsed_offset > 3) ? data.req_data.parsed_offset - 3 : 0;//maybe crlf is split between
        size_t tmp = buffer.find("\r\n\r\n", start_index);
        if (tmp == npos)
        {
            if (buffer.size() > MAX_HEADERS_LENGTH)
                throw 400 ;
            data.req_data.parsed_offset = (buffer.size() > 3) ? buffer.size() - 3 : 0;
            return false;
        }
        else
        {
            data.req_data.parsed_offset = tmp;
            data.req_data.end_headers_found = true;
        }
    }
    size_t headers_start;
    valid_request_line(buffer.c_str() , headers_start, data);
    data.req_data.content_length = validate_headers(headers_start, data, server_map[data.server_fd]);
    if (data.req_data.content_length < 0)
        throw 400;
    if (data.req_data.content_length > data.req_data.max_body_size )
        throw 400;
    data.req_data.headers_done = true;
    data.req_data.read_buffer.erase(0, data.req_data.parsed_offset + 4);
    if  (data.req_data.is_chunked)
    {
        data.req_data.chunk_buffer = data.req_data.read_buffer;
        data.req_data.read_buffer.clear();
    }
    if (data.headers.find("connection") != data.headers.end())
    {
        std::string& connection =  data.headers["connection"];
        std::transform(connection.begin(),  connection.end(),  connection.begin(), to_lower);
        std::vector<std::string> elements;
        split(elements, connection, ", ");
        for (size_t i = 0 ; i < elements.size();  i++)
        {
            if (elements[i] == "close")
            {
                data.keep_alive = false;
                break;
            }
            data.keep_alive = (elements[i]  == "keep-alive");
        }
    }
    return true;
}


#include "Parser.hpp"

bool finished_body(const std::string& body_start, size_t content_length)
{
    return body_start.size() >= content_length;
}

bool valid_method(const std::string& method, size_t method_end)
{
    const char* valid[6] = {"GET", "POST", "PUT", "DELETE", "HEAD", "OPTIONS"};
    for(int i = 0; i < 6 ; i++)
    {
        if (method.compare(0, method_end, valid[i]) == 0)
            return true;
    }
    return false;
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


bool check_body(Data& client_data)
{
    if (client_data.content_length > 0)
    {
        std::string& buffer = client_data.read_buffer;
        size_t body_start = buffer.find("\r\n\r\n") + 4; // maybe client_data.parsed_offset
        if (!finished_body(buffer.c_str() + body_start, client_data.content_length))
            return false;
    }
    return true;
}

std::string valid_request_line(const std::string& buffer, size_t& headers_start, std::string& request)
{
    std::string::size_type method_end = buffer.find(' ');
    if (method_end == std::string::npos)
            throw 400;
    if (!valid_method(buffer, method_end))
        throw 400;
    std::string::size_type path_pos = buffer.find(' ', method_end + 1);
    if (path_pos == std::string::npos)
        throw 400;
    int version_end = buffer.find("\r\n", path_pos + 1) ;
    check_version(buffer.c_str() + path_pos + 1);
    headers_start = version_end + 2;
    request = buffer.substr(0, headers_start); 
    return buffer.substr(0, method_end); 
}

int extract_content_length(const std::string& content_length)
{
    size_t header_end = content_length.find("\r\n");

    size_t semicolon = content_length.find(':') + 1;
    std::string value = content_length.substr(semicolon, header_end - semicolon);
    size_t start = 0;
    while (start < value.size() && (value[start] == ' ' || value[start] == '\t'))
        start++;
    size_t stop = value.size();
    while (stop > start && (value[stop - 1] == ' ' || value[stop - 1] == '\t'))
        stop--;
    for (size_t i = start; i < stop; i++)
    {
        if (!std::isdigit((unsigned char)value[i]))
            throw 400; //invalid header
    }
    value = value.substr(start, stop - start);
    return std::atoi(value.c_str());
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
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

void check_header(const std::string& header, size_t& headers_length, Data& data)
{
    StringMap& headers = data.headers;
    size_t line_end = header.find("\r\n");
    headers_length += line_end;
    if (line_end > MAX_HEADER_LENGTH)
        throw 431;
    if (headers_length > MAX_HEADERS_LENGTH)
        throw 431;

    size_t semicolon_pos = header.find(':');
    if (semicolon_pos == 0 || semicolon_pos == std::string::npos || semicolon_pos > line_end)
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

int validate_headers(size_t headers_start, const std::string& method, Data& data)
{
    size_t end_pos = data.parsed_offset;
    std::string& headers = data.read_buffer;
    size_t line_end = headers_start;
    size_t headers_length = 0;

    while(line_end < end_pos)
    {
        size_t previous = line_end;
        line_end = headers.find("\r\n", previous);
        if (line_end == std::string::npos)
            break;
        check_header(headers.c_str() + previous, headers_length, data);
        line_end += 2;
    }

    StringMap& elements = data.headers;
    if (elements.find("host") == elements.end())
        throw 400;
    if(method == "POST" || method == "PUT")
    {
        if (elements.find("content-length") == elements.end())
            throw 411;
        size_t content_location = headers.find("content-length");
        return (extract_content_length(headers.c_str() + content_location));
    }
    return (0);
}

bool feed(Data& data)
{
    std::string& buffer = data.read_buffer;
    if (!data.end_headers_found)
    {
        size_t start_index = (data.parsed_offset > 3) ? data.parsed_offset - 3 : 0;//maybe crlf is split between
        size_t tmp = buffer.find("\r\n\r\n", start_index);
        if (tmp == std::string::npos)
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
    std::string method ("");
    size_t line_start (0);
    if ( buffer.size() >= 2 && buffer[0] == '\r' && buffer[1] == '\n')
        line_start = 2;
    size_t headers_start;
    method = valid_request_line(buffer.c_str() + line_start, headers_start, data.request);
    data.content_length = validate_headers(headers_start, method, data );
    data.headers_done = true;
    return true;
}


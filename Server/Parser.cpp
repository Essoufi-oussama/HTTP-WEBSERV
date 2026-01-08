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
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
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
        if (line_end == std::string::npos)
            break;
        check_header(headers.c_str() + previous, headers_length, data.headers);
        line_end += 2;
    }

    StringMap& elements = data.headers;
    if (elements.find("host") == elements.end())
        throw 400;
    if(data.method == "POST" || data.method == "PUT")
    {
        if (elements.find("content-length") == elements.end())
            throw 411;
        return (extract_content_length(elements["content-length"]));
    }
    return (0);
}

bool feed(ClientData& data)
{
    if (data.headers_done) // just added check later
        return true ;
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
    size_t line_start (0);
    if ( buffer.size() >= 2 && buffer[0] == '\r' && buffer[1] == '\n')
        line_start = 2;
    size_t headers_start;
    data.method = valid_request_line(buffer.c_str() + line_start, headers_start, data.request);
    data.content_length = validate_headers(headers_start, data );
    data.headers_done = true;
    if (data.content_length > 0)
        data.read_buffer = data.read_buffer.substr(data.parsed_offset + 4 , data.read_buffer.length() - data.parsed_offset + 4);
    return true;
}

void boundary_search(ClientData& data)
{
    size_t boundary_end = data.upload.boundary.length();
    size_t boundary_pos;
  
    if (data.upload.first_boundary)
    {
        boundary_pos = data.read_buffer.find(data.upload.boundary + "\r\n");
        if (boundary_pos == std::string::npos)
        {
            data.upload.break_loop = true;
            return ;
        }
        data.upload.first_boundary = false;
    }
    else
    {
        boundary_pos = data.read_buffer.find(data.upload.boundary);
        if (boundary_pos == std::string::npos)
        {
            data.upload.break_loop = true;
            return ;
        }
        if (data.read_buffer.find(data.upload.boundary + "--") )
        {
            // if (data.content_length > data.upload.bytes_received)
            //     throw 400;
            data.upload.state = DONE;
            data.read_buffer.clear();
            return;
        }
    }
    boundary_end += 2; //skip /r/n
    data.upload.state = PARSING_HEADERS;
    data.read_buffer = data.read_buffer.substr(boundary_end + boundary_pos, data.read_buffer.length() - (boundary_end + boundary_pos));
}

void sanitize_filename(std::string& filename)
{
    size_t last_slash = filename.find_last_of("/\\");

    if (last_slash != std::string::npos)
        filename = filename.substr(last_slash + 1);
    std::string newfilename;
    for (size_t i = 0; i < filename.size(); i++)
    {
        if (std::isalnum((unsigned char)filename[i]) || filename[i] == '.' || filename[i] == '_' || filename[i] == '-')
            newfilename += filename[i];
        else
            newfilename += '_';
    }
    if (newfilename.empty() || newfilename[0] == '.')
        newfilename = "file";
    if (newfilename.size() > 100)
        newfilename.resize(100);
    
    // check later
    filename = std::to_string(std::time(nullptr)) + "_" + newfilename;
}

void validate_upload_headers(ClientData& data, size_t end_headers)
{
    size_t headers_length = 0;
    size_t line_end = 0;

    while(line_end < end_headers)
    {
        size_t previous = line_end;
        line_end = data.read_buffer.find("\r\n", previous);
        if (line_end == std::string::npos)
            break;
        check_header(data.read_buffer.c_str() + previous, headers_length, data.upload.headers);
        line_end += 2;
    }
    if (data.upload.headers.find("content-disposition") == data.upload.headers.end())
    {
        throw 400;
    }
    std::string& val = data.upload.headers["content-disposition"]; 
    size_t start_index = (data.upload.headers["content-disposition"][0] == ' ') ? 1 : 0;
    if (val.compare(start_index, 10, "form-data;") != 0)
        throw 400;
    size_t name_pos = val.find("name=\"", start_index + 10);
    if (name_pos == std::string::npos)
        throw 400;
    size_t closing_quote  = val.find('\"', name_pos + 6);
    if (closing_quote == std::string::npos)
        throw 400;
    size_t filename_pos = val.find("filename=\"", closing_quote);
    if (filename_pos == std::string::npos)
        throw 400;
    filename_pos += 10;
    closing_quote = val.find('\"', filename_pos);
    if (closing_quote == std::string::npos)
        throw 400;

    data.upload.curr_filename = val.substr(filename_pos, closing_quote - filename_pos);
}


void parse_upload_headers(ClientData& data)
{
    size_t end_headers = data.read_buffer.find("\r\n\r\n");
    if (end_headers == std::string::npos)
    {
        data.upload.break_loop = true;
        return ;
    }
    validate_upload_headers(data, end_headers);
    sanitize_filename(data.upload.curr_filename);

    std::cout << data.upload.curr_filename << '\n';
    data.upload.filenames.push_back(data.upload.curr_filename);
    data.read_buffer = data.read_buffer.substr(end_headers + 4);

    data.upload.state = STREAMING;
}
void stream_file(ClientData& data)
{
    data.upload.state = DONE;
}

void handle_upload(ClientData& data)
{
    upload_state& state = data.upload.state;

    data.upload.getbytes = true;
    data.upload.break_loop = false;
    while (true)
    {
        if (state == LOOKING_BOUNDARY)
            boundary_search(data);
        else if (state == PARSING_HEADERS)
            parse_upload_headers(data);
        else if (state == STREAMING)
            stream_file(data);
        else if (state == DONE)
            break;
        if (data.upload.break_loop)
            break ;
    }
}

void initialise_post_request(ClientData& data)
{
    if(data.headers.find("content-type") == data.headers.end())
    {
        throw 400;
    }
    std::string& value = data.headers["content-type"];
    if(value.find("multipart/form-data") != std::string::npos)
    {
        size_t boundary_pos = value.find("boundary=");
        if (boundary_pos == std::string::npos)
        {
            throw 400;
        }
        boundary_pos += 9;
        data.upload.boundary = "--" + value.substr(boundary_pos, value.length() - boundary_pos) ;
        data.upload.state = LOOKING_BOUNDARY;
        data.upload.bytes_received = data.read_buffer.length();
        data.upload.first_boundary = true;
        data.is_upload = true;
    }
}

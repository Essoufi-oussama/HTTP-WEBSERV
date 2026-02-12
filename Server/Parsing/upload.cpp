#include "../../Webserv.hpp"

void boundary_search(ClientData& data)
{
    size_t boundary_end = data.upload.boundary.length();
    size_t boundary_pos;

    boundary_pos = data.req_data.read_buffer.find(data.upload.boundary);
    if (boundary_pos == npos)
    {
        return ;
    }
    size_t end_boundary = data.req_data.read_buffer.find(data.upload.boundary + "--") ;
    if (end_boundary != npos && boundary_pos == end_boundary)
    {

        size_t check_pos =  end_boundary + boundary_end  + 2;
        if (data.req_data.read_buffer.length()  <= check_pos + 1 || data.req_data.read_buffer[check_pos] != '\r' ||  data.req_data.read_buffer[check_pos + 1] != '\n' )
            return;
        data.upload.state = DONE;
        data.req_data.read_buffer.clear();
        data.upload.headers.clear();
        return;
    }
    size_t check_pos =  boundary_pos + boundary_end;
    if (data.req_data.read_buffer.length()  <= check_pos + 1 || data.req_data.read_buffer[check_pos] != '\r' ||  data.req_data.read_buffer[check_pos + 1] != '\n' )
        return;
    boundary_end += 2; //skip /r/n
    data.upload.state = PARSING_HEADERS;
    data.req_data.read_buffer.erase(0, boundary_pos + boundary_end);
}

#include <sstream>
#include <ctime>
#include <unistd.h> // access

void sanitize_filename(std::string& filename, std::string& path)
{
    size_t last_slash = filename.find_last_of("/\\");
    if (last_slash != npos)
        filename = filename.substr(last_slash + 1);

    std::string newfilename;
    for (size_t i = 0; i < filename.size(); ++i)
    {
        if (std::isalnum(static_cast<unsigned char>(filename[i])) ||
            filename[i] == '.' ||
            filename[i] == '_' ||
            filename[i] == '-')
        {
            newfilename += filename[i];
        }
        else
        {
            newfilename += '_';
        }
    }

    if (newfilename.empty() || newfilename[0] == '.')
        newfilename = "file";

    if (newfilename.size() > 100)
        newfilename.resize(100);

    std::ostringstream oss;
    oss << path << std::time(NULL) << "_";
    std::string base = oss.str();

    filename = base + newfilename;

    int counter = 1;
    while (access(filename.c_str(), F_OK) == 0)
    {
        std::ostringstream tmp;
        tmp << base << counter << "_" << newfilename;
        filename = tmp.str();
        ++counter;
    }
}


std::string validate_upload_headers(ClientData& data, size_t end_headers)
{
    size_t headers_length = 0;
    size_t line_end = 0;

    while(line_end < end_headers)
    {
        size_t previous = line_end;
        line_end = data.req_data.read_buffer.find("\r\n", previous);
        if (line_end == npos)
            break;
        check_header(data.req_data.read_buffer.c_str() + previous, headers_length, data.upload.headers);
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
    if (name_pos == npos)
        throw 400;
    size_t closing_quote  = val.find('\"', name_pos + 6);
    if (closing_quote == npos)
        throw 400;
    size_t filename_pos = val.find("filename=\"", closing_quote);
    if (filename_pos == npos)
    {
        data.upload.is_name_field = true;
        return "";
    } 
    filename_pos += 10;
    closing_quote = val.find('\"', filename_pos);
    if (closing_quote == npos)
        throw ;
    return val.substr(filename_pos, closing_quote - filename_pos);
}

void parse_upload_headers(ClientData& data)
{
    size_t end_headers = data.req_data.read_buffer.find("\r\n\r\n");
    if (end_headers == npos)
    {
        return ;
    }
    std::string file_name = validate_upload_headers(data, end_headers);
    data.upload.state = STREAMING;
    data.req_data.read_buffer.erase(0, end_headers + 4);
    if (data.upload.is_name_field)
        return ;
    sanitize_filename(file_name, data.upload.upload_path);
    data.upload.filenames.push_back(file_name);
  
    //check if file exist later
    data.upload.curr_file = open(file_name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (data.upload.curr_file == -1)
    {
        throw 500;
    }
    
}

void stream_file(ClientData& data)
{
    std::string &boundary = data.upload.boundary;

    size_t found_boundary = data.req_data.read_buffer.find(boundary);

    if (found_boundary == npos)
    {
        if (data.upload.is_name_field)
        {
            data.req_data.read_buffer.clear();
            return ;
        }
        if (boundary.size() >= data.req_data.read_buffer.size())
        {
            return;
        }
        int bytes = write(data.upload.curr_file, data.req_data.read_buffer.c_str(), data.req_data.read_buffer.size() - boundary.size());
        if (bytes <= 0)
            throw 500 ;
        data.req_data.read_buffer.erase(0, bytes);
        }
    else
    {
        // -2 to skip /r/n
        data.upload.state = LOOKING_BOUNDARY;
        if (data.upload.is_name_field)
        {
            data.req_data.read_buffer.erase(0, found_boundary);
            data.upload.headers.clear();
            data.upload.is_name_field = false;
            return;
        }
        int bytes = write(data.upload.curr_file, data.req_data.read_buffer.c_str(), found_boundary - 2);
        if (bytes <= 0)
            throw 500 ;
        close(data.upload.curr_file);
        data.upload.curr_file = -1;
        data.upload.headers.clear();
        data.req_data.read_buffer.erase(0, found_boundary);
    }
}

void handle_multiform_upload(ClientData& data)
{
    bool progress = false;
    try
    {
        do
        {
            size_t old_size = data.req_data.read_buffer.size();
            switch (data.upload.state)
            {
                case LOOKING_BOUNDARY:
                    boundary_search(data);
                    break;
                case PARSING_HEADERS:
                    parse_upload_headers(data);
                    break;
                case STREAMING:
                    stream_file(data);
                    break;
                case DONE:
                    break;
            }
            progress = (data.req_data.read_buffer.size() < old_size);
        } while (progress && data.upload.state != DONE);
        
    }
    catch(int status_code)
    {
        for (size_t i = 0; i < data.upload.filenames.size(); i++)
        {
            std::remove(data.upload.filenames[i].c_str());
        }
        throw status_code;
    }
}

void  Server::initialise_session_body(ClientData& data)
{
    Location *location = check_location(data.server_fd, data.path);
    if (location == NULL )
        throw 404;
    StringMap::iterator it = data.headers.find("content-type");
    if(it == data.headers.end())
        throw 400;
    std::string value = it->second;
    std::transform(value.begin(), value.end(), value.begin(), to_lower);
    if (value == "application/x-www-form-urlencoded")
    {
        if (!data.req_data.is_chunked &&  data.req_data.content_length > BUFFER_SIZE)
            throw 400;
        data.req_data.session_body = true;
        return ;
    }
}

void   open_octet_file(ClientData& data)
{
    std::string filename("") ;
    StringMap::iterator it = data.headers.find("content-disposition");

    if (it != data.headers.end())
    {
        std::string& val = it->second;
        size_t filename_pos = val.find("filename=\"");
        if (filename_pos != npos)
        {
            size_t closing_quote = val.find("\"", filename_pos + 10);
            if (closing_quote != npos)
                filename = val.substr(filename_pos +  10, closing_quote);\
        }
    }
    sanitize_filename(filename, data.upload.upload_path);
    data.upload.curr_file = open(filename.c_str(),  O_CREAT |  O_RDWR , 0644);
    if (data.upload.curr_file == -1)
        throw  500;
    data.upload.filenames.push_back(filename);
}

void Server::initialise_upload_request(ClientData& data, int fd)
{
    str			token;
	
    if  (data.req_data.session_body)
        return ;
    Location *location = check_location(data.server_fd, data.path);
    if (location == NULL )
        throw 404;
    if (!location->upload)
        throw 403;
    token = get_cookie_value(fd, "session_token");
    if (location->login && !token_validity(token))
        throw 403;
    StringMap::iterator it = data.headers.find("content-type");
    if(it == data.headers.end())
        throw 400;
    std::string& value = it->second;
    std::string content_type = value;
    size_t semicolon = content_type.find(';');
    if (semicolon != npos)
        content_type = content_type.substr(0, semicolon);
    std::transform(content_type.begin(), content_type.end(), content_type.begin(), to_lower);
    if(content_type == "multipart/form-data")
    {
        size_t boundary_pos = value.find("boundary=");
        if (boundary_pos == npos)
        {
            throw 400;
        }
        boundary_pos += 9;
        data.upload.boundary = "--" + value.substr(boundary_pos, value.length() - boundary_pos);
        data.upload.state = LOOKING_BOUNDARY;
        data.req_data.is_upload = true;
    }
    else if (content_type == "application/octet-stream")
    {
        data.req_data.is_upload = true;
        data.upload.is_octet_stream = true;
    }
    else
        throw 400;
    if(location->is_upload_location)
        data.upload.upload_path = location->upload_location;
    else
        data.upload.upload_path = location->root;
    if (!data.upload.upload_path.empty() &&
    data.upload.upload_path[data.upload.upload_path.size() - 1] != '/')
    {
        data.upload.upload_path += '/';
    }
    if (data.upload.is_octet_stream)
    {
        open_octet_file(data);
    }
}

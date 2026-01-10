#include "Parser.hpp"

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
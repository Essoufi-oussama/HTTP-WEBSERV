#include "../Webserv.hpp"

void Server::initialise_post_request(ClientData& client_data, int fd)
{
    if  (client_data.req_data.post_initialised)
        return;
    if(client_data.is_cgi &&  client_data.cgi_data.cgi_fd == -1 && (client_data.req_data.is_chunked || client_data.req_data.content_length > 0))
    {
        std::ostringstream oss;
        oss << "/tmp/" << std::time(NULL) << "_cgi";
        client_data.cgi_data.cgi_filename = oss.str();
        while (access( client_data.cgi_data.cgi_filename.c_str(), F_OK) == 0)
            client_data.cgi_data.cgi_filename +=  "_";
        client_data.cgi_data.cgi_fd = open( client_data.cgi_data.cgi_filename.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (client_data.cgi_data.cgi_fd == -1)
            throw 500;
    }
    else if (client_data.method == "POST" && !client_data.is_cgi && !client_data.req_data.is_upload)
    {
        initialise_session_body(client_data);
        initialise_upload_request(client_data, fd);
    }
    client_data.req_data.post_initialised  = true;
}

void write_cgi_body(ClientData &data)
{
    size_t max_write;
    if(!data.req_data.is_chunked)
        max_write = data.req_data.content_length - data.req_data.bytes_received;
    else
        max_write = data.req_data.read_buffer.size(); // don't send ktr mn content-length
    size_t bytes_to_write = std::min(data.req_data.read_buffer.size(), max_write);

    size_t offset = 0;
    while (offset < bytes_to_write)
    {
        ssize_t n = write(data.cgi_data.cgi_fd, data.req_data.read_buffer.data() + offset, bytes_to_write - offset);
        if (n > 0)
        {
            offset += n;
            if (!data.req_data.is_chunked)
                data.req_data.bytes_received += n;
        }
        if (n <= 0)
        {
            throw 500;
        }
    }
    data.req_data.read_buffer.erase(0, offset);
}


void  handle_octet_upload(ClientData& data)
{
    size_t max_write;
    if(!data.req_data.is_chunked)
    {
        if (data.req_data.bytes_received >= data.req_data.content_length)
            return;
        max_write = data.req_data.content_length - data.req_data.bytes_received; // don't send ktr mn content-length
    }
    else
        max_write = data.req_data.read_buffer.size();
    size_t bytes_to_write = std::min(data.req_data.read_buffer.size(), max_write);
    size_t offset = 0;
    while (offset < bytes_to_write)
    {
        ssize_t n = write(data.upload.curr_file, data.req_data.read_buffer.data() + offset, bytes_to_write - offset);
        if (n > 0)
        {
            offset += n;
            if (!data.req_data.is_chunked)
                data.req_data.bytes_received += n;
        }
        if (n <= 0)
        {
            throw 500;
        }
    }
    data.req_data.read_buffer.erase(0, offset);
}

bool handle_post_request(ClientData& client_data)
{
    if (client_data.cgi_data.cgi_fd != -1)
    {
        write_cgi_body(client_data);
        if  (client_data.req_data.is_chunked && client_data.req_data.state != CHUNKING_DONE)
            return 0;
        else if (!client_data.req_data.is_chunked && client_data.req_data.bytes_received < client_data.req_data.content_length )
            return 0;
        else
        {
            close(client_data.cgi_data.cgi_fd);
            client_data.cgi_data.cgi_fd = -1;
        }
    }
    else if (client_data.req_data.is_upload)
    {
        if (client_data.upload.is_octet_stream)
        {
            handle_octet_upload(client_data);
            if(!client_data.req_data.is_chunked && client_data.req_data.bytes_received <  client_data.req_data.content_length)
                return 0;
            else if  (client_data.req_data.is_chunked && client_data.req_data.state != CHUNKING_DONE)
                return 0;
            close(client_data.upload.curr_file);
        }
        else
        {
            handle_multiform_upload(client_data);
            if (client_data.upload.state != DONE)
            {
                return 0;
            }
        }
    }
    else if(client_data.req_data.session_body)
    {
        if(!client_data.req_data.is_chunked && (ssize_t) client_data.req_data.read_buffer.size() <  client_data.req_data.content_length)
            return 0;
        else if  (client_data.req_data.is_chunked && client_data.req_data.state != CHUNKING_DONE)
        {
            if (client_data.req_data.read_buffer.size() >  BUFFER_SIZE)
                throw 400;
            return 0;
        }
    }
    return 1;
}
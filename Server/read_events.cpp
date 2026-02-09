#include "../Webserv.hpp"

// enable delete of file

void Server::initialise_post_request(ClientData& client_data)
{
    if  (client_data.req_data.post_initialised)
        return;
    if(client_data.is_cgi &&  client_data.cgi_data.cgi_fd == -1 && (client_data.req_data.is_chunked || client_data.req_data.content_length > 0))
    {
        client_data.cgi_data.cgi_filename = "/tmp/" + std::to_string(std::time(nullptr)) + "_cgi";
        while (access( client_data.cgi_data.cgi_filename.c_str(), F_OK) == 0)
            client_data.cgi_data.cgi_filename +=  "_";
        client_data.cgi_data.cgi_fd = open( client_data.cgi_data.cgi_filename.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (client_data.cgi_data.cgi_fd == -1)
            throw 500;
    }
    else if (client_data.method == "POST" && !client_data.is_cgi && !client_data.req_data.is_upload)
    {
        initialise_session_body(client_data);
        initialise_upload_request(client_data);
    }
    client_data.req_data.post_initialised  = true;
}

void write_cgi_body(ClientData &data)
{
    size_t max_write;
    if(!data.req_data.is_chunked)
        max_write = data.req_data.content_length - data.req_data.bytes_received;
    else
        max_write = data.req_data.read_buffer.size();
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

void make_client_writable(int fd,  int epoll_fd)
{
    epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLOUT | EPOLLRDHUP | EPOLLHUP | EPOLLERR;
    event.data.fd = fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event);
}


void extract_size(ClientData& data)
{
    std::string& buff = data.req_data.chunk_buffer;
    size_t crlf_pos = buff.find("\r\n");
    if  (crlf_pos == npos)
    {
        data.req_data.break_chunk_loop =  true;
        return  ;
    }
    data.req_data.chunk_size = std::stoi( data.req_data.chunk_buffer.substr(0, crlf_pos),  nullptr,  16);
    if (data.req_data.chunk_size  <  0)
        throw 400;
    else if (data.req_data.chunk_size == 0)
        data.req_data.state = CHUNKING_DONE;
    else
        data.req_data.state  =  EXTRACTING_DATA;
    data.req_data.chunk_bytes += data.req_data.chunk_size;
    if (data.req_data.chunk_bytes > data.req_data.max_body_size)
        throw 400;
    buff.erase(0, crlf_pos +  2);
}

void extract_data(ClientData& data)
{
    std::string& buff = data.req_data.chunk_buffer;

    if (static_cast<int>(buff.size()) < data.req_data.chunk_size + 2)
    {
        data.req_data.break_chunk_loop = true;
        return;
    }
    if (buff[data.req_data.chunk_size] != '\r' || buff[data.req_data.chunk_size + 1] != '\n')
    {
        throw 400; // chunk data must end with crlf
    }
    data.req_data.read_buffer.append(buff.substr(0,  data.req_data.chunk_size));
    buff.erase(0, data.req_data.chunk_size + 2);
    data.req_data.chunk_size = 0;
    data.req_data.state  =  EXTRACTING_SIZE;
}

void unchunk(ClientData& data)
{
    data.req_data.break_chunk_loop =  false;
    while(1)
    {
        switch (data.req_data.state)
        {
            case EXTRACTING_SIZE:
                extract_size(data);
                break;
            case EXTRACTING_DATA:
                extract_data(data);
                break;
            case  CHUNKING_DONE:
                return;
        }
        if (data.req_data.break_chunk_loop)
            return ;
    }
}

void  handle_octet_upload(ClientData& data)
{
    size_t max_write; //check
    if(!data.req_data.is_chunked)
    {
        if (data.req_data.bytes_received >= data.req_data.content_length)
            return;
        max_write = data.req_data.content_length - data.req_data.bytes_received;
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
                std::cout << client_data.req_data.read_buffer;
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
void Server::client_read(int fd, ClientData& client_data)
{
    char buffer[BUFFER_SIZE];

    ssize_t bytes = recv(fd, buffer, BUFFER_SIZE, 0);
    if (bytes == 0)
    {
		safe_close(fd);
        return;
    }
    if (bytes < 0)
    {
        safe_close(fd);
        std::cout  << "client  read  error\n";
        return;
    }
    client_data.last_activity = std::time(nullptr);
    if (client_data.req_data.is_chunked)
        client_data.req_data.chunk_buffer.append(buffer, bytes);
    else
        client_data.req_data.read_buffer.append(buffer, bytes);
    try
    {
        if (!client_data.req_data.headers_done && !feed(client_data))
            return ;
        if (client_data.req_data.is_chunked)
            unchunk(client_data);
        initialise_post_request(client_data);
        if (!handle_post_request(client_data))
            return;
        make_client_writable(fd,  epoll_fd);
    }
    catch(int code)
    {
        make_client_writable(fd, epoll_fd);
        throw  code;
    }
}


void Server::add_new_connection(int server_fd)
{
    int count = 0;

    Server_data& server_data = server_map[server_fd];
    while(count++ < MAX_CLIENTS_AT_TIME)
    {
        ClientData client_data;
        socklen_t addr_len = sizeof(client_data.client_addr);
        std::memset(&client_data.client_addr, 0, sizeof(client_data.client_addr));
        int client_fd = accept(server_fd, (sockaddr *) &client_data.client_addr, &addr_len);
        if (client_fd == -1)
            break ;
        fcntl(client_fd, F_SETFL, O_NONBLOCK);
        client_data.server_fd = server_fd;
        client_data.req_data.max_body_size = server_data.cmbs;
        client_map.insert(std::make_pair(client_fd, client_data));
        struct   epoll_event server_events;
        server_events.data.fd = client_fd;
        server_events.events = EPOLLIN | EPOLLRDHUP | EPOLLHUP | EPOLLERR;
        epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &server_events);
        std::cout << "New client connection: ";
        print_client_addr(client_data);  
        std::cout << " on " << server_data.host << ':' << server_data.port << '\n';
    }
}

void Server::read_events(int fd)
{
    if (server_map.find(fd) != server_map.end())
        add_new_connection(fd);
    else if (client_map.find(fd) != client_map.end())
        client_read(fd, client_map[fd]);
}

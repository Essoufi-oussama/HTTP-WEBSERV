#include "../Webserv.hpp"



void extract_size(ClientData& data)
{
    std::string& buff = data.req_data.chunk_buffer;
    size_t crlf_pos = buff.find("\r\n");
    if  (crlf_pos == npos)
    {
        data.req_data.break_chunk_loop =  true;
        return  ;
    }
    std::string hex_str = data.req_data.chunk_buffer.substr(0, crlf_pos);
    char *endptr;
    long value = std::strtol(hex_str.c_str(), &endptr, 16);

    if (*endptr != '\0')
        throw 400;
    data.req_data.chunk_size = value;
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

// enable delete of file
void make_client_writable(int fd,  int epoll_fd)
{
    epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLOUT | EPOLLRDHUP | EPOLLHUP | EPOLLERR;
    event.data.fd = fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event);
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
    client_data.last_activity = std::time(NULL);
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
        initialise_post_request(client_data, fd);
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

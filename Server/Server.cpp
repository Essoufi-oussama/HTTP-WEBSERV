#include "../Webserv.hpp"

void Server::client_read(int fd, ClientData& client_data)
{
    char buffer[BUFFER_SIZE];

    while (1)
    {
        int bytes = recv(fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes < 0)
        {
            safe_close(fd, client_map);
            std::cout << "Client disconnected fd " << fd << ".\n";
            return ;
        }
        else if (bytes == 0)
        {
            safe_close(fd, client_map);
            std::cout << "Client disconnected fd " << fd << ".\n";
            return ;
        }
        buffer[bytes] = 0;
        client_data.read_buffer += buffer;
        try
        {
            if (!client_data.headers_done && !feed(client_data))
            {
                if (bytes < BUFFER_SIZE - 1)
                    break ;
                continue;
            }
            if (client_data.method == "POST" && !client_data.is_upload)
            {
                initialise_post_request(client_data);
                client_data.upload.max_body_size = server_map[client_data.server_fd].cmbs;
            }
            if (client_data.is_upload)
            {
                if (client_data.upload.getbytes)
                    client_data.upload.bytes_received += bytes;
                handle_upload(client_data);
                if (client_data.upload.state != DONE)
                    continue ;
            }
            // std::cout << "request type: " << client_data.method << '\n' ;
            // std::cout << "----headers---\n";
            // for (auto&x : client_data.headers)
            // {
            //     std::cout << x.first << ':' << x.second << '\n';
            // }
            // make client writable
            break;
        }
        catch(int error_code)
        {
            // send_error_code(fd, error_code);
            std::cout << "caught error code " << error_code << '\n';
            return ;
        }
    }
}

void Server::safe_close(int fd, ClientDataMap& map) {
    if (fd == -1) 
        return;
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
    close(fd);
    map.erase(fd);
}

Server::Server()
{
    // epoll_fd = epoll_create1(0);
    // if (epoll_fd == -1)
    //     throw std::runtime_error("epoll_create");
    // int yes = 1;
    // addrinfo *p,*res, hints;
    // memset(&hints, 0, sizeof(hints));
    // hints.ai_socktype = SOCK_STREAM;
    // hints.ai_family = AF_UNSPEC;
    // if (getaddrinfo(NULL, "8080", &hints, &res) == -1)
    //     throw std::runtime_error("getaddrinfo fail");
    // for (p = res; p != NULL ;p = p->ai_next)
    // {
    //     int sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
    //     if (sockfd == -1)
    //         continue;
    //     if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1)
    //     {
    //         close(sockfd);
    //         perror("setosockopt");
    //         throw std::runtime_error("setsockopt failed");
    //     }
    //     if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1)
    //     {
    //         close(sockfd);
    //         continue;
    //     }
    //     server_socket = sockfd;
    //     break;
    // }
    // freeaddrinfo(res);
    // if (p == NULL)
    // {
    //     throw std::runtime_error("Error couldn't bind to any ip address");
    // }
    // int opts = fcntl(server_socket, F_GETFL);
    // fcntl(server_socket, F_SETFL, opts | O_NONBLOCK);
    // if (listen(server_socket, BACKLOG) == -1)
    // {
    //     perror("listen");
    //     throw std::runtime_error("Listen failed");
    // }
    // struct epoll_event server_event;
    // server_event.data.fd = server_socket;
    // server_event.events = EPOLLIN;
    // epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_socket, &server_event);
    // std::cout << "Server listning on Port 8080\n" ;
}


void Server::disconnect_events(int fd)
{
    if (client_map.find(fd) != client_map.end())
    {
        Server_data& data = server_map.find(client_map[fd].server_fd)->second;
        std::cout << "client disconnected from " << data.host << ':' << data.port << '\n';
        safe_close(fd, client_map);
    }
}

void Server::read_events(int fd)
{
    if (server_map.find(fd) != server_map.end())
    {
        add_new_connection(fd);
    }
    else if (client_map.find(fd) != client_map.end())
        client_read(fd, client_map[fd]);
}

void Server::add_new_connection(int server_fd)
{
    int count = 0;
    while(count++ < MAX_CLIENTS_AT_TIME)
    {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1)
            break ;
        Server_data& server_data = server_map[server_fd];
        std::cout << "New client connection on " << server_data.host << ':' << server_data.port << '\n';
        fcntl(client_fd, F_SETFL, O_NONBLOCK);
        ClientData client_data;
        client_data.server_fd = server_fd;
        client_map.insert(std::make_pair(client_fd, client_data));
        struct   epoll_event server_events;
        server_events.data.fd = client_fd;
        server_events.events = EPOLLIN | EPOLLRDHUP | EPOLLHUP | EPOLLERR;
        epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &server_events);
    }
}

Server::Server(std::vector<Server_data>& server_configs)
{
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1)
        throw std::runtime_error("epoll_create");
    int yes = 1;
    addrinfo *p,*res, hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;

    for (size_t i = 0; i < server_configs.size(); i++)
    {
        Server_data &data = server_configs[i];
        if (getaddrinfo(data.host.c_str(), data.port.c_str(), &hints, &res) == -1)
            throw std::runtime_error("couldn't resolve " + data.host + " in port " + data.port +'\n');
        int server_socket;
        for(p = res; p != NULL; p = p->ai_next)
        {
            int sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            if (sockfd == -1)
                continue;
            if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1)
            {
                close(sockfd);
                perror("setosockopt");
                throw std::runtime_error("setsockopt failed");
            }
            if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1)
            {
                close(sockfd);
                continue;
            }
            server_socket = sockfd;
            break;
        }
        freeaddrinfo(res);
        if (p == NULL)
        {

            std::cerr << "error couldn't bind to any ip address for " << data.host << ':' << data.port << '\n';
            continue;
        }
        fcntl(server_socket, F_SETFL, O_NONBLOCK);
        if (listen(server_socket, BACKLOG) == -1)
        {
            perror("listen");
            throw std::runtime_error("Listen failed");
        }
        struct epoll_event server_event;
        memset(&server_event, 0, sizeof(server_event));
        server_event.data.fd = server_socket;
        server_event.events = EPOLLIN;
        epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_socket, &server_event);
        std::cout << "Server " << data.host << " listning on port " << data.port << '\n';
        server_map.insert(std::make_pair(server_socket, data));
    }
    if (!server_map.size())
        throw std::runtime_error("couldn't connect to any server");
}

void Server::run()
{
    struct epoll_event events[MAX_EVENTS];

    while(1)
    {
       int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
       for (int i = 0; i < n ; i++)
       {
            int fd = events[i].data.fd;
            if (events[i].events & EPOLLIN)
                read_events(fd);
            // if (events[i].events & EPOLLOUT)
            //     write_events(fd);
            if(events[i].events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR))
            {
                disconnect_events(fd);
            }
       }
    }
}

Server::~Server()
{
    close(epoll_fd);
    // close clients
}

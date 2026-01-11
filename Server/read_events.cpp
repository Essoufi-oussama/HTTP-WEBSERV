#include "../Webserv.hpp"

void Server::client_read(int fd, ClientData& client_data)
{
    char buffer[BUFFER_SIZE];

    while (1)
    {
        int bytes = recv(fd, buffer, BUFFER_SIZE , 0);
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
        client_data.read_buffer.append(buffer, bytes);
        // std::cout << client << '\n';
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
            std::cout << "request type: " << client_data.method << '\n' ;
            std::cout << "path :" << client_data.path << '\n';
            std::cout << "----headers---\n";
            for (auto&x : client_data.headers)
            {
                std::cout << x.first << ':' << x.second << '\n';
            }
            // make client writable
            epoll_event event;
            memset(&event, 0, sizeof(event));
            event.events = EPOLLOUT | EPOLLRDHUP | EPOLLHUP | EPOLLERR;
            event.data.fd = fd;
            epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event);
            break;
        }
        catch(int error_code)
        {
            // send_error_code(fd, error_code);
            std::cout << "caught error code " << error_code << '\n';
            safe_close(fd, client_map);
            return ;
        }
    }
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

void Server::read_events(int fd)
{
    if (server_map.find(fd) != server_map.end())
    {
        add_new_connection(fd);
    }
    else if (client_map.find(fd) != client_map.end())
        client_read(fd, client_map[fd]);
}


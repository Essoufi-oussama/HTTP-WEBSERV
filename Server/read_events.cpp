#include "../Webserv.hpp"

// enable delete of file

void Server::initialise_post_request(ClientData& client_data)
{
    if(client_data.is_cgi && client_data.content_length > 0 && client_data.cgi_data.cgi_fd == -1)
    {
        client_data.cgi_data.cgi_filename = "/tmp/" + std::to_string(std::time(nullptr)) + "_cgi";
        while (access( client_data.cgi_data.cgi_filename.c_str(), F_OK) == 0)
            client_data.cgi_data.cgi_filename +=  "_";
        client_data.cgi_data.cgi_fd = open( client_data.cgi_data.cgi_filename.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (client_data.cgi_data.cgi_fd == -1)
            throw 500;
        return ;
    }
    else if (client_data.method == "POST" && !client_data.is_upload)
        initialise_upload_request(client_data);
}

void write_cgi_body(ClientData &data)
{
    size_t max_write = data.content_length - data.bytes_received;
    size_t bytes_to_write = std::min(data.read_buffer.size(), max_write);

    size_t offset = 0;
    while (offset < bytes_to_write)
    {
        ssize_t n = write(data.cgi_data.cgi_fd, data.read_buffer.data() + offset, bytes_to_write - offset);
        if (n > 0)
        {
            offset += n;
            data.bytes_received += n;
        }
        if (n <= 0)
        {
            throw 500;
        }
    }
    data.read_buffer.erase(0, offset);
}

void Server::client_read(int fd, ClientData& client_data)
{
    char buffer[BUFFER_SIZE];
    ssize_t bytes;

    while ((bytes = recv(fd, buffer, BUFFER_SIZE, 0)) > 0)
    {
        client_data.read_buffer.append(buffer, bytes);
        try
        {
            if (!client_data.headers_done && !feed(client_data))
            {
                if (bytes < BUFFER_SIZE - 1)
                    break ;
                continue;
            }
            initialise_post_request(client_data);
            
            if (client_data.cgi_data.cgi_fd != -1)
            {
                std::cout << client_data.cgi_data.cgi_fd << '\n';
                write_cgi_body(client_data);
                if (client_data.bytes_received < client_data.content_length)
                    return ;
                else
                {
                    close(client_data.cgi_data.cgi_fd);
                    client_data.cgi_data.cgi_fd = -1;
                }
            }
            else if (client_data.is_upload)
            {
                if (client_data.upload.getbytes)
                    client_data.upload.bytes_received += bytes;
                handle_upload(client_data);
                if (client_data.upload.state != DONE)
                    return ;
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
            File file;
			if (server_map[fd].err_pages.find(error_code) != server_map[fd].err_pages.end())
			{
				file.filename = server_map[fd].err_pages[error_code];
				start_sending_file(fd, file);
				continue ;
			}
			file.is_error = true;
			str error_page = err_page(error_code, http_status_text(error_code));
			client_map[fd].write_buffer = "HTTP/1.0 "+ itostring(error_code) +" "+ http_status_text(error_code) +"\r\nContent-Type: text/html\r\nContent-Length: ";
			client_map[fd].write_buffer += itostring(error_page.length());
			client_map[fd].write_buffer += "\r\n\r\n";
			client_map[fd].write_buffer += error_page;
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
			{
				safe_close(fd, client_map);
				return ;
			}
			pending_responses.insert(std::make_pair(fd, file));
            return ;
        }
    }
    if (bytes == 0)
    {
        safe_close(fd, client_map);
        std::cout << "client disconnected \n";
        return;
    }
    if (bytes < 0)
        return ;
    // std::cout << "request type: " << client_data.method << '\n' ;
    // std::cout << "path :" << client_data.path << '\n';
    // std::cout << "----headers---\n";
    // std::cout << "query :" << client_data.cgi_data.query << std::endl;
    // std::cout << "is_cgi :" << client_data.is_cgi << std::endl;
    // for (auto &x : client_data.headers)
    // {
    //     std::cout << x.first << ':' << x.second << '\n';
    // }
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
        client_data.max_body_size = server_data.cmbs;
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

#include "../Webserv.hpp"

volatile sig_atomic_t gSignalStatus = 1;

void Server::keep_alive(int fd)
{
	ClientData new_client;
    epoll_event event;

	new_client.server_fd = client_map[fd].server_fd;
	new_client.req_data.max_body_size = client_map[fd].req_data.max_body_size;
	new_client.keep_alive = true;
    new_client.client_addr = client_map[fd].client_addr;
    new_client.last_activity = std::time(NULL);


    ClientDataMap::iterator it = client_map.find(fd);
    if(it == client_map.end())
        return;
    ClientData& data = it->second;
    if (data.cgi_data.cache != -1)
        close(data.cgi_data.cache);
    if (data.cgi_data.read_fd != -1)
        close(data.cgi_data.read_fd);
    if(data.upload.curr_file != -1)
        close(data.upload.curr_file);
    if (!client_map[fd].cgi_data.cgi_output.empty())
        std::remove(client_map[fd].cgi_data.cgi_output.c_str());
    bool incomplete_octet_stream = (data.upload.is_octet_stream && ((data.req_data.is_chunked && data.req_data.state != CHUNKING_DONE ) || (!data.req_data.is_chunked && data.req_data.bytes_received < data.req_data.content_length)));
    bool incomplete_multipart = (!data.upload.is_octet_stream && data.upload.state != DONE);
    if (data.req_data.is_upload && (incomplete_multipart || incomplete_octet_stream))
    {
        for (size_t i = 0; i < data.upload.filenames.size(); i++)
        {
            std::remove(data.upload.filenames[i].c_str());
        }
    }
    
	client_map.erase(fd);
	client_map.insert(std::make_pair(fd, new_client));
    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN | EPOLLHUP | EPOLLERR;
    event.data.fd = fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event);
	if (pending_responses.find(fd) != pending_responses.end())
	{
		if (pending_responses[fd].is_reg)
		{
			if (pending_responses[fd].is_cgi)
				remove(client_map[fd].cgi_data.cgi_output.c_str());
			if (!pending_responses[fd].is_head)
			{
				delete pending_responses[fd].file;
				delete[] pending_responses[fd].buff;
			}
		}
		if (pending_responses[fd].d)
			closedir(pending_responses[fd].d);
		pending_responses.erase(fd);
	}
}

void Server::print_client_addr(ClientData& data)
{
    unsigned int ip = ntohl(data.client_addr.sin_addr.s_addr);
    unsigned short port = ntohs(data.client_addr.sin_port);

    unsigned int b4 = ip % 256; ip /= 256;
    unsigned int b3 = ip % 256; ip /= 256;
    unsigned int b2 = ip % 256; ip /= 256;
    unsigned int b1 = ip % 256;
    std::cout<< b1 << "." << b2 << "." << b3 << "." << b4 << ":" << port ;
}

void Server::safe_close(int fd) 
{
    if (fd == -1)
        return;
    ClientDataMap::iterator it = client_map.find(fd);
    if(it == client_map.end())
        return;
    ClientData& data = it->second;
    std::cout << "disconnecting client: ";
    print_client_addr(data);
    std::cout << '\n';
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
    if (data.cgi_data.cache != -1)
        close(data.cgi_data.cache);
    if (data.cgi_data.read_fd != -1)
        close(data.cgi_data.read_fd);
    if(data.upload.curr_file != -1)
        close(data.upload.curr_file);
    if (!client_map[fd].cgi_data.cgi_output.empty())
        std::remove(client_map[fd].cgi_data.cgi_output.c_str());
    bool incomplete_octet_stream = (data.upload.is_octet_stream && ((data.req_data.is_chunked && data.req_data.state != CHUNKING_DONE ) || (!data.req_data.is_chunked && data.req_data.bytes_received < data.req_data.content_length)));
    bool incomplete_multipart = (!data.upload.is_octet_stream && data.upload.state != DONE);
    if (data.req_data.is_upload && (incomplete_multipart || incomplete_octet_stream))
    {
        for (size_t i = 0; i < data.upload.filenames.size(); i++)
        {
            std::remove(data.upload.filenames[i].c_str());
        }
    }
	if (pending_responses.find(fd) != pending_responses.end())
	{
		if (pending_responses[fd].is_reg)
		{
			if (pending_responses[fd].is_cgi)
				remove(client_map[fd].cgi_data.cgi_output.c_str());
			if (!pending_responses[fd].is_head)
			{
				delete pending_responses[fd].file;
				delete[] pending_responses[fd].buff;
			}
		}
		if (pending_responses[fd].d)
			closedir(pending_responses[fd].d);
		pending_responses.erase(fd);
	}
    client_map.erase(fd);
    close(fd);
}

void Server::disconnect_events(int fd)
{
    if (client_map.find(fd) != client_map.end())
    {
        Server_data& data = server_map.find(client_map[fd].server_fd)->second;
        std::cout << "client disconnected from " << data.host << ':' << data.port << '\n';
        safe_close(fd);
    }
}

Server::Server(std::vector<Server_data>& server_configs)
{
    epoll_fd = epoll_create(69);
    if (epoll_fd == -1)
        throw std::runtime_error("epoll_create");
    int yes = 1;
    addrinfo *p,*res, hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;

    for (size_t i = 0; i < server_configs.size(); i++)
    {
        res = NULL;
        Server_data &data = server_configs[i];
        if (getaddrinfo(data.host.c_str(), data.port.c_str(), &hints, &res) == -1)
        {
            perror("getaddinfo");
            throw std::runtime_error("critical failure\n");
        }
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
                freeaddrinfo(res);
                throw std::runtime_error("setsockopt failed\n");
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

void siginthandler(int sig)
{
    (void) sig;
    gSignalStatus = 0;
}

void Server::timeout_inactive_clients()
{
    std::time_t current_time = std::time(NULL);
    std::vector<int> clients;
    for (ClientDataMap::iterator it = client_map.begin();it != client_map.end(); ++it)
    {
        if (current_time - it->second.last_activity > 10)
            clients.push_back(it->first);
    }
    for(size_t i = 0; i < clients.size(); i++)
    {
        safe_close(clients[i]);
    }
}

bool Server::valid_error_page(int fd, int code)
{
	if (server_map[client_map[fd].server_fd].err_pages.find(code) != server_map[client_map[fd].server_fd].err_pages.end())
	{
		if (!access(server_map[client_map[fd].server_fd].err_pages[code].c_str(), R_OK))
		{
			return true;
		}
	}
	return false;
}

void Server::send_error_page(int fd, int code)
{
    if (client_map.find(fd) == client_map.end())
        return ;
    ClientData& data = client_map[fd];
    std::cout << "[ERROR] ";
    print_client_addr(client_map[fd]);
    std::cout << ' ' << data.method << ' ' << data.path << ' ' << code << (data.is_cgi ? "CGI" : "") << '\n';
    File file;
    if (valid_error_page(fd, code))
    {
        file.filename = server_map[client_map[fd].server_fd].err_pages[code];
        file.file_stat();
        start_sending_file(fd, file, code);
    }
    else
    {
        file.is_error = true;
        str error_page = err_page(code, http_status_text(code));
        client_map[fd].write_buffer = "HTTP/1.0 "+ itostring(code) + " " + http_status_text(code) + "\r\nContent-Type: text/html\r\nContent-Length: ";
        client_map[fd].write_buffer += itostring(error_page.length());
        if (client_map[fd].keep_alive)
            client_map[fd].write_buffer += "\r\nConnection: keep-alive";
        client_map[fd].write_buffer += "\r\n\r\n";
        client_map[fd].write_buffer += error_page;
        file.bytes_to_send = client_map[fd].write_buffer.length();
        file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
        if (file.bytes_sent == -1)
            safe_close(fd);
        else if (file.bytes_to_send == file.bytes_sent)
            safe_close(fd);
        else
            pending_responses.insert(std::make_pair(fd, file));
    }
}


void Server::run()
{
    struct epoll_event events[MAX_EVENTS];
	time_t	timestamp;

    signal(SIGINT, siginthandler);
	users.insert(std::make_pair("user", "password"));
	std::time(&timestamp);
    while(gSignalStatus)
    {
        int n = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);
        timeout_inactive_clients();
        for (int i = 0; i < n ; i++)
        {
            int fd = events[i].data.fd;
            try
            {
                if (events[i].events & EPOLLIN)
                    read_events(fd);
                else if (events[i].events & EPOLLOUT)
                {
                    if (pending_responses.find(fd) != pending_responses.end())
                    {
                        pending_response(fd);
                    }
                    else if(client_map.find(fd) != client_map.end())
                    {
                        if (client_map[fd].is_cgi)
                        {
                            if (client_map[fd].cgi_finish)
                                sending_cgi_response(fd);
                            else
                                cgi(fd);
                        }
                        else
                            write_events(fd);
                    }
                    if (client_map.find(fd) != client_map.end())
                        client_map[fd].last_activity = std::time(NULL);
                }
                else if(events[i].events & (EPOLLHUP | EPOLLERR))
                {
                    disconnect_events(fd);
                }
            }
            catch(int code)
            {
                send_error_page(fd, code);
            }
        }
    }
}

Server::~Server()
{
    std::vector<int> fds;

    for (ClientDataMap::iterator it = client_map.begin();
        it != client_map.end(); ++it)
    {
        fds.push_back(it->first);
    }

    for (size_t i = 0; i < fds.size(); i++)
    {
        safe_close(fds[i]);
    }
    for (ServerMap::iterator it = server_map.begin(); it != server_map.end(); )
    {
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, it->first, NULL);
        close(it->first);
        server_map.erase(it++);
    }
    std::cout << "\nClosing server\n";
    close(epoll_fd);
}
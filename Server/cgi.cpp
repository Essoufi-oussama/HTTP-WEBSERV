#include "../Webserv.hpp"


void sigalarm_trigger(int sig)
{
    (void)sig;
    kill(0, SIGKILL);
}

char *ft_strdup(std::string str)
{
	char	*dup;
	size_t	i;
	size_t	len;

	i = 0;
	len = str.size();
    try
    {
        dup = new char[len + 1];
    }
    catch (const std::exception& e)
    {
        std::cerr << "new\n";
        throw 500;
    }
    while (i < len)
    {
        dup[i] = str[i];
		i++;
	}
	dup[i] = '\0';
	return (dup);
}

std::string FormatIpnet(in_addr_t ip)
{
    long sendian = ntohl(ip);
    int b1 = sendian & 0XFF;
    int b2 = (sendian >> 8) & 0XFF;
    int b3 = (sendian >> 16) & 0XFF;
    int b4 = (sendian >> 24) & 0XFF;
    return (itostring(b4) + "." + itostring(b3) + "." + itostring(b2) + "." + itostring(b1));
}

char to_upper(char c)
{
    return std::toupper(static_cast<unsigned char>(c));
}

char **create_env(ClientData& client, Server_data& srv, Location *loc)
{
    std::vector<std::string> tmp;
    tmp.push_back(std::string("REQUEST_METHOD=") + trim(client.method));
    tmp.push_back(std::string("QUERY_STRING=" )+ client.cgi_data.query);
    tmp.push_back(std::string("PATH_INFO=" )+ client.cgi_data.path_info);
    if (!client.cgi_data.path_info.empty())
        tmp.push_back(std::string("PATH_TRANSLATED=" )+ loc->root + client.cgi_data.path_info);
    if (client.method == "POST" && client.req_data.content_length != 0)
        tmp.push_back(std::string("CONTENT_LENGTH=" )+ itostring(client.req_data.content_length));
    if (client.method == "POST" && client.headers.find("content-type") != client.headers.end())
        tmp.push_back(std::string("CONTENT-TYPE=" )+ trim(client.headers["content-type"]));
    tmp.push_back("SERVER_SOFTWARE=webserv/1.0");
    if (srv.host == "0.0.0.0")
        tmp.push_back(std::string("SERVER_NAME=") + "localhost");
    else
        tmp.push_back(std::string("SERVER_NAME=") + srv.host);
    tmp.push_back(std::string("SERVER_PORT=" )+ srv.port);
    tmp.push_back("SERVER_PROTOCOL=HTTP/1.0");
    tmp.push_back("GATEWAY_INTERFACE=CGI/1.1");
    tmp.push_back("REDIRECT_STATUS=200");
    tmp.push_back(std::string("SCRIPT_NAME=") + trim(client.path));
    tmp.push_back(std::string("SCRIPT_FILENAME=") + trim(client.cgi_data.req_cgi_file));
    for (std::map<std::string, std::string>::iterator it = client.headers.begin(); it != client.headers.end(); it++)
    {
        if (it->first == "content-length" || it->first == "content-type")
            continue ;
        std::string tmpheader = "http_";
        tmpheader += it->first;
        std::replace(tmpheader.begin(), tmpheader.end(), '-', '_');
        std::transform(tmpheader.begin(), tmpheader.end(), tmpheader.begin(), to_upper);
        tmp.push_back(tmpheader + "=" + trim(it->second));
    }
    tmp.push_back(std::string("REMOTE_ADDR=") + FormatIpnet(client.client_addr.sin_addr.s_addr));
    tmp.push_back(std::string("REMOTE_PORT=") + itostring(ntohs(client.client_addr.sin_port)));
    char **env = new char *[tmp.size() + 1];
    size_t i = 0;
    while(i < tmp.size())
    {
        env[i] = ft_strdup(tmp[i]);
        i++;
    }
    env[i] = NULL;
    return env;
}

bool check_nph(std::string file)
{
    size_t slash = file.find_last_of("/");
    if (slash != npos)
        file = file.substr(slash + 1);
    size_t pos = file.find("_");
    if (pos != npos)
    {
        std::string tmp = file.substr(0, pos);
        if (tmp == "nph")
            return true;
        else
            return false;
    }
    return false;
}

void handle_headers(std::string& buff, ClientData& client)
{
    std::vector<std::string> arr;
    std::string body;
    size_t pos = buff.find("\r\n\r\n");
    size_t separator_len = 4;
    if (pos == npos)
    {
        pos = buff.find("\n\n");
        separator_len = 2;
    }
    if (pos == npos)
        throw 502;
    else
    {
        std::string tmp = buff.substr(0, pos);
        body = buff.substr(pos + separator_len);
        std::vector<std::string> headers;
        std::vector<std::string> tmp_arr;
        int flag_status = 0;
        int flag_type = 0;
        if (separator_len == 4)
            split(headers, tmp, "\r\n");
        else
            split(headers, tmp, "\n");
        for (size_t i = 0; i < headers.size(); i++)
        {
            if (headers[i].size() > MAX_HEADER_LENGTH)
                throw 502;
            if (headers[i].find("\r")  != npos || headers[i].find("\n") != npos)
                throw 502;
            std::string str = headers[i];
            std::transform(str.begin(), str.end(), str.begin(), to_lower);
            std::vector<std::string> t;
            size_t colon = str.find(":");
            if (colon == npos)
                throw 502;
            t.push_back(str.substr(0, colon));
            t.push_back(str.substr(colon + 1));
            if (trim(t[1]).empty())
                throw 502;
            if (trim(t[0]) == "content-type")
                flag_type = 1;
            if (trim(t[0]) == "status")
            {
                size_t sec = headers[i].find(":");
                std::string status = headers[i].substr(sec + 1);
                arr.push_back("HTTP/1.0 " + trim(status));
                flag_status = 1;
            }
            else
                tmp_arr.push_back(headers[i]);
        }
        if (!flag_status)
            arr.push_back("HTTP/1.0 200 OK");
        for (size_t i = 0; i < tmp_arr.size(); i++)
            arr.push_back(tmp_arr[i]);
        if (!flag_type)
            arr.push_back("Content-Type: text/html");
    }
    buff.clear();
    for (size_t i = 0; i < arr.size(); i++)
    {
        if (i)
            client.cgi_data.headers += "\r\n";
        client.cgi_data.headers += arr[i];
    }
    buff += body;
}

void Server::cgi_response(int fd)
{
    char buff[32000];
    int status;
    if (client_map[fd].write_buffer.size() >= 32000)
    {
        if (!check_nph(client_map[fd].cgi_data.req_cgi_file) && !client_map[fd].cgi_data.first)
        {
            try{
                handle_headers(client_map[fd].write_buffer, client_map[fd]);
            }catch(int err)
            {
                kill(client_map[fd].cgi_data.pid, SIGKILL);
                waitpid(client_map[fd].cgi_data.pid, NULL, 0);
                close(client_map[fd].cgi_data.read_fd);
                client_map[fd].cgi_data.read_fd = -1;
                close(client_map[fd].cgi_data.cache);
                client_map[fd].cgi_data.cache = -1;
                std::remove(client_map[fd].cgi_data.cgi_output.c_str());
                client_map[fd].cgi_data.cgi_output.clear();
                throw err;
            }
            client_map[fd].cgi_data.first = true;
        }
        int wlen = write(client_map[fd].cgi_data.cache, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.size());
        client_map[fd].write_buffer.clear();
        if (wlen == -1)
        {
            kill(client_map[fd].cgi_data.pid, SIGKILL);
            waitpid(client_map[fd].cgi_data.pid, NULL, 0);
            close(client_map[fd].cgi_data.read_fd);
            client_map[fd].cgi_data.read_fd = -1;
            close(client_map[fd].cgi_data.cache);
            client_map[fd].cgi_data.cache = -1;
            std::remove(client_map[fd].cgi_data.cgi_output.c_str());
            client_map[fd].cgi_data.cgi_output.clear();
            std::cerr << "write\n";
            throw 500;
        }
        return;
    }
    int len = read(client_map[fd].cgi_data.read_fd, buff, 32000);
    if (len == 0)
    {
        waitpid(client_map[fd].cgi_data.pid, &status, 0);
        close(client_map[fd].cgi_data.read_fd);
        client_map[fd].cgi_data.read_fd = -1;
        if (WIFSIGNALED(status))
        {
            std::remove(client_map[fd].cgi_data.cgi_output.c_str());
            client_map[fd].cgi_data.cgi_output.clear();
            if ((WTERMSIG(status) == SIGALRM || WTERMSIG(status) == SIGKILL))
                throw 504;
            else
            {
                std::cerr << "signal\n";
                throw 500;
            }
        }
        else
        {
            if (WEXITSTATUS(status) != 0)
            {
                std::remove(client_map[fd].cgi_data.cgi_output.c_str());
                client_map[fd].cgi_data.cgi_output.clear();
                std::cerr << "exit status\n";
                throw 500;
            }
        }
        if (client_map[fd].write_buffer.size())
        {
            if (!check_nph(client_map[fd].cgi_data.req_cgi_file) && !client_map[fd].cgi_data.first)
            {
                handle_headers(client_map[fd].write_buffer, client_map[fd]);
                client_map[fd].cgi_data.first = true;
            }
            int wlen = write(client_map[fd].cgi_data.cache, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.size());
            client_map[fd].write_buffer.clear();
            if (wlen == -1)
            {
                close(client_map[fd].cgi_data.cache);
                client_map[fd].cgi_data.cache = -1;
                std::remove(client_map[fd].cgi_data.cgi_output.c_str());
                client_map[fd].cgi_data.cgi_output.clear();
                std::cerr << "write\n";
                throw 500;
            }
        }
        close(client_map[fd].cgi_data.cache);
        client_map[fd].cgi_data.cache = -1;
        client_map[fd].cgi_finish = true;        
        return;
    }
    else if (len == -1)
        return;
    else
        client_map[fd].write_buffer.append(buff, len);
}

static void check_file(std::string path)
{
    if (!access(path.c_str(), F_OK))
    {
        if (access(path.c_str(), R_OK))
            throw 403;
    }
    else
        throw 404;
}

void Server::cgi(int fd)
{
    if (client_map[fd].cgi_data.cgi_run)
    {
        cgi_response(fd);
        return;
    }
    Location *l;
    l = check_location(client_map[fd].server_fd, client_map[fd].path);
    client_map[fd].cgi_data.req_cgi_file = l->root + get_file_form_uri(l->path, client_map[fd].path, l->root);
    std::string path = client_map[fd].cgi_data.req_cgi_file;
    check_file(path);
    int p_fd[2];
    int in_fd = -1;
    if (client_map[fd].method == "POST" && !client_map[fd].cgi_data.cgi_filename.empty())
    {
        in_fd = open(client_map[fd].cgi_data.cgi_filename.c_str(), O_RDONLY);
        if (in_fd == -1)
        {
            std::cerr << "open\n";
            throw 500;
        }
        std::remove(client_map[fd].cgi_data.cgi_filename.c_str());
        client_map[fd].cgi_data.cgi_filename.clear();
    }
    std::string executable;
    size_t p = path.find_last_of('.');
    if (p == npos)
    {
        std::cerr << "dot\n";
        throw 500;
    }
    std::string exet = path.substr(p);
    char **env = create_env(client_map[fd], server_map[client_map[fd].server_fd], l);
    executable = server_map[client_map[fd].server_fd].cgi_exe_path[exet];
    char *arg[] = {(char *)executable.c_str(), (char *)path.c_str(), NULL};
    if (pipe(p_fd) != 0)
    {
        perror("pipe :");
        close(in_fd);
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        throw 500;
    }
    fcntl(p_fd[0], F_SETFL, O_NONBLOCK);
    client_map[fd].cgi_data.pid = fork();
    if (client_map[fd].cgi_data.pid == -1)
    {
        perror("fork :");
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        close(p_fd[1]);
        close(p_fd[0]);
        close(in_fd);
        throw 500;
    }
    else if (client_map[fd].cgi_data.pid == 0)
    {
        close(epoll_fd);
        for (std::map<int, ClientData>::iterator it = client_map.begin(); it != client_map.end(); it++)
        {
            close(it->first);
            if (it->second.cgi_data.read_fd != -1)
                close(it->second.cgi_data.read_fd);
            if (it->second.cgi_data.cache != -1)
                close(it->second.cgi_data.cache);
            if (it->second.cgi_data.cgi_fd != -1)
                close(it->second.cgi_data.cgi_fd);
        }
        for (std::map<int, Server_data>::iterator it = server_map.begin(); it != server_map.end(); it++)
            close(it->first);
        signal(SIGALRM, sigalarm_trigger);
        alarm(5);
        if (client_map[fd].method == "POST" && in_fd != -1)
        {
            if (dup2(in_fd , STDIN_FILENO) == -1)
            {
                close(in_fd);
                close(p_fd[1]);
                close(p_fd[0]);
                for (int i = 0; env[i]; i++)
                    delete[] env[i];
                delete[] env;
                exit(1);
            }
            close(in_fd);
        }
        close(p_fd[0]);
        if (dup2(p_fd[1], STDOUT_FILENO) == -1)
        {
            close(in_fd);
            close(p_fd[1]);
            close(p_fd[0]);
            for (int i = 0; env[i]; i++)
                delete[] env[i];
            delete[] env;
            exit(1);
        }
        close(p_fd[1]);
        execve(executable.c_str(), arg, env);
        perror("execve");
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        exit(1);
    }
    else
    {
        close(p_fd[1]);
        if(in_fd != -1)
            close(in_fd);
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        client_map[fd].cgi_data.read_fd = p_fd[0];
        client_map[fd].cgi_data.cgi_run = true;
        client_map[fd].cgi_data.cgi_output = "/tmp/" + itostring(fd) + "_cgi_ss";
        while (access(client_map[fd].cgi_data.cgi_filename.c_str(), F_OK) == 0)
            client_map[fd].cgi_data.cgi_filename +=  "_";
        client_map[fd].cgi_data.cache = open(client_map[fd].cgi_data.cgi_output.c_str(), O_CREAT | O_RDWR | O_APPEND, 0666);
        if (client_map[fd].cgi_data.cache == -1)
        {
            
            kill(client_map[fd].cgi_data.pid, SIGKILL);
            waitpid(client_map[fd].cgi_data.pid, NULL, 0);
            close(client_map[fd].cgi_data.read_fd);
            client_map[fd].cgi_data.read_fd = -1;
            perror("open: ");
            throw 500;
        }
    }
}
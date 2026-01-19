#include "../Webserv.hpp"

char	*ft_strdup(std::string str)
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

char **create_env(ClientData& client)
{
    char **env = new char*[client.headers.size() + 2];
    size_t i = 0;
    StringMap::iterator it = client.headers.begin();
    while (i < client.headers.size())
    {
        env[i++] = ft_strdup(it->first + "=" + trim(it->second));
        it++;
    }
    env[i] = ft_strdup("query=" + client.query);
    env[i + 1] = NULL;
    return env;
}

std::vector<std::string> parse_headers(const std::string& headers)
{
    size_t line_end = headers.find("\r\n", 0);
    std::vector<std::string> arr_header;
    while(line_end != npos)
    {
        if (line_end > MAX_HEADER_LENGTH)
            throw 400;
    
        size_t semicolon_pos = headers.find(':');
        if (semicolon_pos == 0 || semicolon_pos == npos || semicolon_pos > line_end)
            throw 400;
        for (size_t i = 0; i < semicolon_pos; i++)
        {
            if (std::isspace(headers[i]))
                throw 400;
        }
        for (size_t i = semicolon_pos; i < line_end; i++)
        {
            if ((headers[i] < 32 && headers[i] != 9) || headers[i] == 127)
                throw 400;
        }
        std::string tmp = headers.substr(line_end);
        arr_header.push_back(tmp);
        line_end = headers.find("\r\n", line_end + 1);
    }
    return arr_header;
}

int Server::cgi(int fd)
{
    int p_fd[2];
    char buff[4096];
    std::string content;
    int in_fd = -1;
    if (!client_map[fd].cgi_filename.empty())
    {
        in_fd = open(client_map[fd].cgi_filename.c_str(), O_RDONLY);
        if (in_fd == -1)
            throw 500;
        unlink(client_map[fd].cgi_filename.c_str());
    }
    char **env = create_env(client_map[fd]);
    std::string filename = client_map[fd].req_cgi_file;
    size_t p = filename.find_last_of('.');
    if (p == npos)
        throw 500;
    std::string exet = filename.substr(p);
    std::string executable = server_map[client_map[fd].server_fd].cgi_exe_path[exet];
    char *arg[] = {(char *)executable.c_str(), (char *)filename.c_str(), NULL};
    if (pipe(p_fd) != 0)
        throw 500;
    int pid = fork();
    if (pid == -1)
    {
        close(p_fd[1]);
        close(p_fd[0]);
        throw 500;
    }
    else if (pid == 0)
    {
        if (in_fd != -1)
        {
            if (dup2(in_fd , STDIN_FILENO) == -1)
                exit(1);
            close(in_fd);
        }
        close(p_fd[0]);
        if (dup2(p_fd[1], STDOUT_FILENO) == -1)
            exit(1);
        close(p_fd[1]);
        execve(executable.c_str(), arg, env);
        exit(1);
    }
    else
    {
        int status;
        int len;
        std::vector<std::string> arr_header;
        close(p_fd[1]);
        while ((len = read(p_fd[0], buff, 4096)) > 0)
            content.append(buff, len);
        wait(&status);
        close(p_fd[0]);
        if (in_fd != -1)
            close(in_fd);
        if (WEXITSTATUS(status) != 0)
            throw 500;
        size_t bon = content.find("\r\n\r\n");
        if (bon != npos)
        {
            std::string headers = content.substr(0, bon);
            arr_header = parse_headers(headers);
            content.erase(content.begin(), content.begin() + bon);
        }
        if (bon == npos || !arr_header.size())
        {
            arr_header.push_back("Content-Length: " + itostring(content.size()) + "\r\n");
            arr_header.push_back("Content -Type : text/html\r\n");
            arr_header.push_back("HTTP/1.0 200 OK\r\n");
        }
        std::cout << "----cgi_headers----\n" << std::endl;
        for(auto &it : arr_header)
            std::cout << it << std::endl;
        std::cout << std::endl;
        // std::cout << "----cgi_body----\n"<< content << std::endl;
        safe_close(fd, client_map);
    }
    return 0;
}
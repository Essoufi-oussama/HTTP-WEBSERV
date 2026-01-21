#include "../Webserv.hpp"


// Script file exists? 
// ├─ NO  → 404 Not Found
// └─ YES → Is executable?
        //    ├─ NO  → 403 Forbidden
        //    └─ YES → Can execute? 
                    //   ├─ NO (fork/exec failed) → 500 Internal Server Error
                    //   └─ YES → Script runs? 
                                //  ├─ Times out → 504 Gateway Timeout
                                //  ├─ Crashes/exits non-zero → 500 Internal Server Error
                                //  ├─ Invalid output → 502 Bad Gateway
                                //  └─ Success → Return script's output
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
    size_t last = 0;
    std::vector<std::string> arr_header;
    while(line_end != npos)
    {
        if (line_end - last > MAX_HEADER_LENGTH)
            throw 500;
    
        size_t semicolon_pos = headers.find(':');
        if (semicolon_pos == 0 || semicolon_pos == npos || semicolon_pos > line_end)
            throw 500;
        for (size_t i = 0; i < semicolon_pos; i++)
        {
            if (std::isspace(headers[i]))
                throw 500;
        }
        for (size_t i = semicolon_pos; i < line_end; i++)
        {
            if ((headers[i] < 32 && headers[i] != 9) || headers[i] == 127)
                throw 500;
        }
        std::string tmp = headers.substr(line_end);
        arr_header.push_back(tmp);
        last = line_end;
        line_end = headers.find("\r\n", line_end + 1);
    }
    return arr_header;
}

static bool check_nph(std::string file)
{
    size_t pos = file.find("-");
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

static void handle_headers(std::string& buff)
{
    size_t pos = buff.find("\n\n");
    std::vector<std::string> arr_headers;
    if (pos == npos)
        pos = buff.find("\r\n\r\n");
    if (pos != npos)
    {
        std::string headers = buff.substr(0, pos);
        classic_split(arr_headers, headers, "\r\n");
        for (size_t i = 0; i < arr_headers.size(); i++)
        {
            std::vector<std::string> tmp;
            split(tmp, arr_headers[i], ":");
            if (tmp.size() != 2)
            {
                std::cout << arr_headers[i] + "\n";
                    throw 502;
            }
            else
            {
                if (tmp[0] == "status")
                {
                    arr_headers[i] = "http/1.0 " + tmp[1];
                }
            }
        }
    }
    std::string body = buff.substr(pos);
    arr_headers.push_back("Content-length: " + itostring(body.size()));
    buff.clear();
    for (size_t i = 0; i < arr_headers.size(); i++)
    {
        buff += arr_headers[i];
        buff += "\r\n";
    }
    buff += "\r\n";
    buff += body;
    std::cout << buff << std::endl;
}

int Server::cgi(int fd, File& file)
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
    bool nph = check_nph(filename);
    std::string executable;
    size_t p = filename.find_last_of('.');
    if (p == npos)
        throw 500;
    std::string exet = filename.substr(p);
    executable = server_map[client_map[fd].server_fd].cgi_exe_path[exet];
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
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        exit(1);
    }
    else
    {
        int status;
        int len;
        std::vector<std::string> arr_header;
        close(p_fd[1]);
        while ((len = read(p_fd[0], buff, 4096)) > 0)
            client_map[fd].write_buffer.append(buff, len);
        waitpid(pid, &status, 0);
        for (int i = 0; env[i]; i++)
            delete[] env[i];
        delete[] env;
        close(p_fd[0]);
        if (in_fd != -1)
            close(in_fd);
        if (WEXITSTATUS(status))
            throw 500;
        if (!nph)
            handle_headers(client_map[fd].write_buffer);
        file.bytes_to_send = client_map[fd].write_buffer.length();
        file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
        if (file.bytes_sent == -1)
        {
            pending_responses.erase(fd);
            safe_close(fd, client_map);
            throw 500;
        }
        if (file.bytes_sent < file.bytes_to_send)
            pending_responses.insert(std::make_pair(fd, file));
        else
            safe_close(fd, client_map);
    }
    return 0;
}
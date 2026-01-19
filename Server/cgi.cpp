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
        size_t len;
        while ((len = read(p_fd[0], buff, 4096)) > 0)
            content.append(buff, len);
        wait(&status);
        close(p_fd[0]);
        close(p_fd[1]);
        if (in_fd != -1)
            close(in_fd);
        if (WEXITSTATUS(status) != 0)
            throw 500;
        std::cout << "----cgi_body----\n" << content << std::endl;
        safe_close(fd, client_map);
    }
    return 0;
}
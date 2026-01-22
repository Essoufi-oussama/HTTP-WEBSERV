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

// static bool check_nph(std::string file)
// {
//     size_t pos = file.find("_");
//     if (pos != npos)
//     {
//         std::string tmp = file.substr(0, pos);
//         std::cout << tmp << std::endl;
//         if (tmp == "nph")
//             return true;
//         else
//             return false;
//     }
//     return false;
// }


int Server::cgi(int fd)
{
    int p_fd[2];
    // char buff[4096];
    int in_fd = -1;
    if (!client_map[fd].cgi_filename.empty())
    {
        in_fd = open(client_map[fd].cgi_filename.c_str(), O_RDONLY);
        if (in_fd == -1)
            throw 500;
        unlink(client_map[fd].cgi_filename.c_str());
    }
    char **env = create_env(client_map[fd]);
    std::string path = client_map[fd].req_cgi_file;
    // bool nph = check_nph(path);
    std::string executable;
    size_t p = path.find_last_of('.');
    if (p == npos)
        throw 500;
    std::string exet = path.substr(p);
    executable = server_map[client_map[fd].server_fd].cgi_exe_path[exet];
    char *arg[] = {(char *)executable.c_str(), (char *)path.c_str(), NULL};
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
    {}
    return 0;
}
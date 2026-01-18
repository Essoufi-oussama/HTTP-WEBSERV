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

std::vector<char *> create_env(ClientData& client)
{
    std::vector<char *> arr;
    for (StringMap::iterator it = client.headers.begin(); it != client.headers.end(); it++)
        arr.push_back(ft_strdup(it->first + "=" + trim(it->second))); //delete
    arr.push_back(ft_strdup("query=" + client.query));
    return arr;
}

int Server::cgi(int fd)
{
    std::vector<char *> env = create_env(client_map[fd]);
    char** argv = env.empty() ? NULL : &env[0];
    std::string filename = client_map[fd].cgi_filename;
    size_t p = filename.find_last_of('.');
    if (p == npos)
        throw 500;
    std::string exet = filename.substr(p);
    std::string executable = server_map[client_map[fd].server_fd].cgi_exe_path[exet];
    char *arg[] = {(char *)executable.c_str(), (char *)filename.c_str(), NULL};
    int pid = fork();
    if (pid == -1)
        throw 500;
    else if (pid == 0)
    {
        execve(executable.c_str(), arg, argv);
    }
    return 0;
}
#include "../Webserv.hpp"

char	*ft_strdup(std::string str)
{
	char	*dup;
	size_t	i;
	size_t	len;

	i = 0;
	len = str.size();
    dup = new char[len + 1];
    while (i < len)
	{
        dup[i] = str[i];
		i++;
	}
	dup[i] = '\0';
	return (dup);
}

std::vector<const char *> create_env(ClientData& client)
{
    std::vector<const char *> arr;
    for (StringMap::iterator it = client.headers.begin(); it != client.headers.end(); it++)
        arr.push_back(ft_strdup(it->first + "=" + trim(it->second))); //delete
    arr.push_back(ft_strdup("query=" + client.query));
    return arr;
}

int Server::cgi(int fd)
{
    try
    {
        std::vector<const char *> env = create_env(client_map[fd]);
        // std::string filename = client_map[fd].
    }
    catch(const std::exception& e)
    {
        throw 500;
    }
    return 0;
}
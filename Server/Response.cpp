#include "../Webserv.hpp"
#include "sys/stat.h"

bool isdir(std::string path)
{
	struct stat statbuf;
	if (stat(path.c_str(), &statbuf) != 0)
		return 0;
	return S_ISDIR(statbuf.st_mode);
}

Location *Server::check_location(int fd)
{
	int &serverfd = client_map[fd].server_fd;
	std::map<std::string, Location> &locations = server_map[serverfd].locations;
	std::string path = client_map[fd].path;
	std::map<std::string, Location>::iterator it;

	it = locations.find(path);
	while (it == locations.end())
	{
		std::size_t pos = path.find_last_of('/');
		if (pos == npos)
			break;
		else
		{
			path = path.substr(0, pos);
		}
		it = locations.find(path);
	}
	if (it == locations.end())
		return NULL;
	return &it->second;
}

str get_file_form_uri(str &location, str uri)
{
	str filename;

	filename = uri.substr(location.length());
	return filename;
}

void Server::write_events(int fd)
{
	std::ifstream file;
	str filename;
	str location;

	if (client_map[fd].method == "GET")
	{
		Location *l = check_location(fd);
		if (l)
		{
			location = l->path;
			std::cout << "\nfound " <<  location << std::endl;
			std::cout << "GET " << get_file_form_uri(l->path, client_map[fd].path) << std::endl;
		}
		else
		{
			std::cout << "404 location not found" << std::endl;
		}
	}
	safe_close(fd, client_map);
}

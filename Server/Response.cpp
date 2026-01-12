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
	while (it == locations.end() || (it->second.is_return && it->second.path != client_map[fd].path))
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
		if (l && l->is_root)
		{
			location = l->root;
			filename = location + get_file_form_uri(l->path, client_map[fd].path);
			std::cout << "GET " << filename << std::endl;
			if (!isdir(filename))
			{
				// not complete
				client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 16\r\n\r\nWork in progress";
				send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
			}
			else if (isdir(filename) && l->autoindex)
			{
				//autoindex
			}
		}
		else if (l && l->is_return)
		{
			// redirection
			client_map[fd].write_buffer = "HTTP/1.1 ";
			client_map[fd].write_buffer += std::to_string(l->reder.first);
			client_map[fd].write_buffer += " Found\r\nLocation: ";
			client_map[fd].write_buffer += l->reder.second;
			client_map[fd].write_buffer += "\r\nContent-Length: 0\r\n\r\n";
			send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
		}
		else
		{
			// 404 not found
			client_map[fd].write_buffer = "HTTP/1.0 404 Not Found\r\nContent-Type: text/plain\r\nContent-Length: 9\r\n\r\nNot Found";
			send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
		}
	}
	safe_close(fd, client_map);
}

#include "../Webserv.hpp"
#include "sys/stat.h"

Location *Server::check_location(int serverfd , std::string& client_path)
{
	std::map<std::string, Location> &locations = server_map[serverfd].locations;
	std::string path = client_path;
	std::map<std::string, Location>::iterator it;
	bool	first = true;

	it = locations.find(path);
	while (it == locations.end() || (it->second.is_return && it->second.path != path))
	{
		std::size_t pos = path.find_last_of('/');
		if (pos == npos && !first)
		{
			it = locations.end();
			break;
		}
		else if (pos == npos && first)
		{
			first = false;
			path.append("/");
		}
		path = path.substr(0, pos);
		it = locations.find(path);
	}
	if (it == locations.end())
	{
		return NULL;
	}
	return &it->second;
}

str get_file_form_uri(str &location, str &uri, str &root)
{
	str filename;
	int offset = 0;

	if (location.length() == 1 && root[root.length() - 1] != '/')
		offset = -1;
	else if (root[root.length() - 1] == '/' && location.length() != 1)
		offset = 1;
	if (location.length() + offset > uri.length())
		return filename;
	filename = uri.substr(location.length() + offset);
	return filename;
}

str	size_of_all_links_in_autoindex(str &path, str client_path)
{
	DIR *d = opendir(path.c_str());
	dirent *rent;
	size_t s = 0;
	
	if (client_path[client_path.length() - 1] != '/')
		client_path.append("/");
	while ((rent = readdir(d)) != NULL)
	{
		s += (strlen(rent->d_name) * 2) + (client_path.length()) + 20; // 20 for "<a href=''></a><br>\n"
	}
	closedir(d);
	return itostring(s + 853); // 853 size of the index template
}

bool list_dir(str &path, ClientData &client, File &response)
{
	dirent *rent;
	str	client_path = client.path;

	if (client_path[client_path.length() - 1] != '/')
		client_path.append("/");
	if (response.d == NULL)
	{
		response.d = opendir(path.c_str());
		client.write_buffer += "<!DOCTYPE html>\n"
		"<html lang=\"en\">\n"
		"<head>\n"
		"    <meta charset=\"UTF-8\">\n"
		"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
		"    <title> autoindex</title>\n"
		"    <style>\n"
		"        * {\n"
		"            margin: 0;\n"
		"            padding: 0;\n"
		"        }\n"
		"        body {\n"
		"            min-height:  100vh;\n"
		"            background-color: #222831;\n"
		"            display: flex;\n"
		"            justify-content: center;\n"
		"            align-items: center;\n"
		"            overflow: hidden;\n"
		"        }\n"
		"        .container {\n"
		"            text-align: center;\n"
		"        }\n"
		"        h1 {\n"
		"            font-family: 'Courier New', Courier, monospace;\n"
		"            font-size: 72px;\n"
		"            color: aliceblue;\n"
		"            margin: 10px 0;\n"
		"        }\n"
		"        .error-code {\n"
		"            font-size: 120px;\n"
		"        }\n"
		"    </style>\n"
		"</head>\n"
		"<body>\n"
		"    <div class=\"container\">\n";
	}
	else
	{
		client.write_buffer.clear();
	}
	while (client.write_buffer.length() < RESPONSE_BUFFER_SIZE && (rent = readdir(response.d)) != NULL)
	{
		client.write_buffer += "<a href='";
		client.write_buffer += client_path;
		client.write_buffer.append(rent->d_name);
		client.write_buffer  += "'>";
		client.write_buffer.append(rent->d_name);
		client.write_buffer += "</a><br>\n";
	}
	if (client.write_buffer.length() > RESPONSE_BUFFER_SIZE)
		return 0;
	client.write_buffer += "    </div>\n"
	"</body>\n"
	"</html>"; // 838
	closedir(response.d);
	response.d = NULL;
	return 1;
}

void File::file_stat()
{
	struct stat statbuf;

	if (stat(filename.c_str(), &statbuf) != 0)
		return ;
	size = statbuf.st_size;
	is_dir = S_ISDIR(statbuf.st_mode);
	is_read = !access(filename.c_str(), R_OK);
	is_exec = !access(filename.c_str(), X_OK);
	is = true;
}

/*
	image/gif
	image/jpeg
	image/png
	video/mp4
	text/css
	text/html
	text/javascript
	text/plain
	application/octet-stream
*/

str content_type(str &file)
{
	size_t pos = file.find_last_of('.');
	str ext;

	if (pos != npos)
	{
		ext = file.substr(pos + 1);
	}
	if (ext == "gif")
		return "image/gif";
	else if (ext == "jpeg")
		return "image/jpeg";
	else if (ext == "png")
		return "image/png";
	else if (ext == "mp4")
		return "video/mp4";
	else if (ext == "css")
		return "text/css";
	else if (ext == "html")
		return "text/html";
	else if (ext == "js")
		return "text/javascript";
	else if (ext == "txt")
		return "text/plain";
	else
		return "application/octet-stream";
}

bool valid_index(Location *l, ClientData &client, File &file)
{
	int fd;
	str index_filename;
	str	root;

	root = l->root;
	if (l->root[l->root.length() -1] != '/')
		root += '/';
	if (client.path == l->path && l->is_index)
	{
		std::vector <str>::iterator i;
		for (i = l->index.begin(); i != l->index.end(); i++)
		{
			index_filename = root + *i;
			fd = open(index_filename.c_str(), O_RDONLY);
			if (fd >= 0)
			{
				close(fd);
				file.filename = index_filename;
				return true;
			}
		}
	}
	return false;
}

void Server::write_events(int fd)
{
	File			file;
	Location		*l;
	size_t			bytes;
	ssize_t			tmp;

	if (pending_responses.find(fd) != pending_responses.end())
	{
		file = pending_responses[fd];
		if (file.bytes_sent < file.bytes_to_send)
		{
			while (file.bytes_sent < file.bytes_to_send)
			{
				tmp = send(fd, client_map[fd].write_buffer.c_str() + file.bytes_sent, file.bytes_to_send - file.bytes_sent, MSG_NOSIGNAL);
				if (tmp == -1)
				{
					if (file.is_reg)
					{
						file.file->close();
						delete file.file;
					}
					pending_responses.erase(fd);
					safe_close(fd, client_map);
					return ;
				}
				else if (tmp == 0)
					break ;
				file.bytes_sent += tmp;
			}
			return ;
		}
		if (file.is_error || file.is_cgi || file.is_index)
		{
			pending_responses.erase(fd);
			safe_close(fd, client_map);
			return ;
		}
		else if (file.is_autoindex)
		{
			list_dir(file.filename, client_map[fd], file);
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
			if (file.bytes_sent == -1 || file.d == NULL)
			{
				pending_responses.erase(fd);
				safe_close(fd, client_map);
			}
			return;
		}
		else if (file.is_read && !file.is_dir)
		{
			file.file->read(file.buff, RESPONSE_BUFFER_SIZE);
			bytes = file.file->gcount();
			if (bytes == 0)
			{
				file.file->close();
				delete file.file;
				pending_responses.erase(fd);
				safe_close(fd, client_map);
				return ;
			}
			client_map[fd].write_buffer.clear();
			client_map[fd].write_buffer.append(file.buff, bytes);
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
			if (file.bytes_sent == -1)
			{
				file.file->close();
				delete file.file;
				pending_responses.erase(fd);
				safe_close(fd, client_map);
				return ;
			}
			return ;
		}
	}
	if (client_map[fd].method == "GET")
	{
		std::cout << "GET " << client_map[fd].path << std::endl;
		l = check_location(client_map[fd].server_fd, client_map[fd].path);
		file.path = l->path;
		if (l && l->is_root)
		{
			file.filename = l->root + get_file_form_uri(l->path, client_map[fd].path, l->root);
			std::cout << "RETURN " << file.filename << std::endl;
			file.file_stat();
			if (!file.is_dir && file.is_exec && client_map[fd].is_cgi)
			{
				file.is_cgi = true;
				try{
					client_map[fd].req_cgi_file = file.filename;
					cgi(fd, file);
                }
                catch (int err)
				{
                    file.is_error = true;
                    file.is_cgi = false;
					str error_page = err_page(err, http_status_text(err));
					client_map[fd].write_buffer = "HTTP/1.0 " + itostring(err) + " " + http_status_text(err) +"\r\nContent-Type: text/html\r\nContent-Length: ";
					client_map[fd].write_buffer += itostring(error_page.length());
					client_map[fd].write_buffer += "\r\n\r\n";
					client_map[fd].write_buffer += error_page;
					file.bytes_to_send = client_map[fd].write_buffer.length();
					file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
					if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
					{
						safe_close(fd, client_map);
						return;
					}
					pending_responses.insert(std::make_pair(fd, file));
				}
				return ;
			}
			else if ((!file.is_dir && file.is_read) || valid_index(l, client_map[fd], file))
			{
				// WIP
				file.file = new std::ifstream;
				file.file->open(file.filename);
				file.file->read(file.buff, RESPONSE_BUFFER_SIZE);
				bytes = file.file->gcount();
				file.is_reg = true;
                if ((bytes < RESPONSE_BUFFER_SIZE && bytes > 0 ) || bytes == (size_t)file.size)
				{
					client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: "+ content_type(file.filename) +"\r\nContent-Length: ";
					client_map[fd].write_buffer += std::to_string(bytes);
					client_map[fd].write_buffer += "\r\n\r\n";
					client_map[fd].write_buffer.append(file.buff, bytes);
					file.bytes_to_send = client_map[fd].write_buffer.length();
					file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
                    if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
                    {
                        file.file->close();
						delete file.file;
						safe_close(fd, client_map);
						return ;
                    }
                    pending_responses.insert(std::make_pair(fd, file));
					return ;
				}
				else if (bytes == RESPONSE_BUFFER_SIZE)
				{
					// work in progress (files bigger then RESPONSE_BUFFER_SIZE)
					client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: "+ content_type(file.filename) +"\r\nContent-Length: ";
					client_map[fd].write_buffer += std::to_string(file.size);
					client_map[fd].write_buffer += "\r\n\r\n";
					client_map[fd].write_buffer.append(file.buff, bytes);
					file.bytes_to_send = client_map[fd].write_buffer.length();
					file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
					if (file.bytes_sent == -1)
					{
						file.file->close();
						delete file.file;
						safe_close(fd, client_map);
						return ;
					}
					pending_responses.insert(std::make_pair(fd, file));
					return ;
				}
			}
			else if (file.is_dir && file.is_read && l->autoindex)
			{
				// index and auto-index (WIP)
				file.is_autoindex = true;
				client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: "+ size_of_all_links_in_autoindex(file.filename, client_map[fd].path) + "\r\n\r\n";
				list_dir(file.filename, client_map[fd], file);
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), 0);
				if (file.bytes_sent == -1 || (file.d == NULL && file.bytes_to_send == file.bytes_sent))
				{
					safe_close(fd, client_map);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
			else if (file.is && !file.is_read)
			{
				// 403
				file.is_error = true;
				client_map[fd].write_buffer = "HTTP/1.0 403 Forbidden\r\nContent-Type: text/html\r\nContent-Length: 9\r\n\r\nForbidden";
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
				if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
				{
					safe_close(fd, client_map);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
			else
			{
				// 404 not found (WIP)
				file.is_error = true;
				str error_page = err_page(404, "404 Page not found");
				client_map[fd].write_buffer = "HTTP/1.0 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: ";
				client_map[fd].write_buffer += itostring(error_page.length());
				client_map[fd].write_buffer += "\r\n\r\n";
				client_map[fd].write_buffer += error_page;
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
				if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
				{
					safe_close(fd, client_map);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
		}
		else if (l && l->is_return)
		{
			// redirection (WIP)
			client_map[fd].write_buffer = "HTTP/1.0 ";
			client_map[fd].write_buffer += itostring(l->reder.first);
			if (l->reder.first == 302)
				client_map[fd].write_buffer += " Found\r\nLocation: ";
			else
				client_map[fd].write_buffer += " Moved Permanently\r\nLocation: ";
			client_map[fd].write_buffer += l->reder.second;
			client_map[fd].write_buffer += "\r\nContent-Length: 0\r\n\r\n";
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
			{
				file.file->close();
				delete file.file;
				safe_close(fd, client_map);
				return ;
			}
			pending_responses.insert(std::make_pair(fd, file));
			return ;
		}
		else
		{
			// 404 not found (WIP)
			file.is_error = true;
			str error_page = err_page(404, "404 Page not found");
			client_map[fd].write_buffer = "HTTP/1.0 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: ";
			client_map[fd].write_buffer += itostring(error_page.length());
			client_map[fd].write_buffer += "\r\n\r\n";
			client_map[fd].write_buffer += error_page;
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1 || file.bytes_to_send == file.bytes_sent)
			{
				file.file->close();
				delete file.file;
				safe_close(fd, client_map);
				return ;
			}
			pending_responses.insert(std::make_pair(fd, file));
			return ;
		}
	}
	safe_close(fd, client_map);
}

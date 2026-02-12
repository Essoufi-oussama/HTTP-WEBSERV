#include "../Webserv.hpp"
#include "sys/stat.h"

Location *Server::check_location(int serverfd , std::string& client_path)
{
	std::map<std::string, Location> &locations = server_map[serverfd].locations;
	std::string path = client_path;
	std::map<std::string, Location>::iterator it;
	bool	first = true;

	it = locations.find(path);
	while (it == locations.end() || (it->second.is_return && it->second.path != client_path))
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
	if (!d)
		throw 500;
	dirent *rent;
	size_t s = 0;
	
	if (client_path[client_path.length() - 1] != '/')
		client_path.append("/");
	while ((rent = readdir(d)) != NULL)
	{
		s += (strlen(rent->d_name) * 2) + (client_path.length()) + 20; // 20 for "<a href=''></a><br>\n"
	}
	closedir(d);
	return itostring(s + 626);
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
		if (!response.d)
			throw 500;
		client.write_buffer += "<!DOCTYPE html>\n"
		"<html lang=\"en\">\n"
		"<head>\n"
		"    <meta charset=\"UTF-8\">\n"
		"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
		"    <title> autoindex</title>\n"
		"     <style>\n"
        "        * {\n"
        "            margin: 0;\n"
        "            padding: 0;\n"
        "        }\n"
        "        body {\n"
        "            min-height:  100vh;\n"
        "            background-color: #222831;\n"
        "            display: flex;\n"
        "        }\n"
        "        a {\n"
        "            font-family: 'Courier New', Courier, monospace;\n"
        "            font-size: 25px;\n"
        "            color: aliceblue;\n"
        "            margin: 20px;\n"
        "        }\n"
        "    </style>\n"
		"</head>\n"
		"<body>\n"
		"    <div class=\"container\">\n";
		client.write_buffer += "<a href='";
		client.write_buffer += client_path;
		client.write_buffer += ".'>.</a><br>\n";
		client.write_buffer += "<a href='";
		client.write_buffer += client_path;
		client.write_buffer += "..'>..</a><br>\n";
	}
	else
	{
		client.write_buffer.clear();
	}
	while (client.write_buffer.length() < RESPONSE_BUFFER_SIZE && (rent = readdir(response.d)) != NULL)
	{
		if (!std::strcmp(".", rent->d_name) || !std::strcmp("..", rent->d_name))
			continue ;
		client.write_buffer += "<a href='";
		client.write_buffer += client_path;
		client.write_buffer.append(rent->d_name);
		client.write_buffer  += "'>";
		client.write_buffer.append(rent->d_name);
		client.write_buffer += "</a><br>\n";
	}
	if (client.write_buffer.length() >= RESPONSE_BUFFER_SIZE)
		return 0;
	client.write_buffer += "    </div>\n"
	"</body>\n"
	"</html>";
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
	is_write = !access(filename.c_str(), W_OK);
	is_exec = !access(filename.c_str(), X_OK);
	is = true;
}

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
	else if (ext == "jpeg" || ext == "jpg")
		return "image/jpeg";
	else if (ext == "png")
		return "image/png";
	else if (ext == "svg" || ext == "svgz")
		return "image/svg+xml";
	else if (ext == "webp")
		return "image/webp";
	else if (ext == "avif")
		return "image/avif";
	else if (ext == "ico")
		return "image/x-icon";
	else if (ext == "bmp")
		return "image/bmp";
	else if (ext == "mp4")
		return "video/mp4";
	else if (ext == "webm")
		return "video/webm";
	else if (ext == "ogg" || ext == "ogv")
		return "video/ogg";
	else if (ext == "avi")
		return "video/x-msvideo";
	else if (ext == "mov")
		return "video/quicktime";
	else if (ext == "mkv")
		return "video/x-matroska";
	else if (ext == "flv")
		return "video/x-flv";
	else if (ext == "wmv")
		return "video/x-ms-wmv";
	else if (ext == "mp3")
		return "audio/mpeg";
	else if (ext == "wav")
		return "audio/wav";
	else if (ext == "oga")
		return "audio/ogg";
	else if (ext == "opus")
		return "audio/opus";
	else if (ext == "m4a")
		return "audio/mp4";
	else if (ext == "aac")
		return "audio/aac";
	else if (ext == "flac")
		return "audio/flac";
	else if (ext == "weba")
		return "audio/webm";
	else if (ext == "html" || ext == "htm")
		return "text/html";
	else if (ext == "css")
		return "text/css";
	else if (ext == "js" || ext == "mjs")
		return "text/javascript";
	else if (ext == "json")
		return "application/json";
	else if (ext == "xml")
		return "application/xml";
	else if (ext == "txt")
		return "text/plain";
	else if (ext == "csv")
		return "text/csv";
	else if (ext == "md")
		return "text/markdown";
	else if (ext == "pdf")
		return "application/pdf";
	else
		return "application/octet-stream";
}

std::vector <str>::iterator valid_index(Location *l, File &file)
{
	str index_filename;
	str	root;

	std::vector <str>::iterator i;
	if (file.is_dir && l->is_index)
	{
		root = file.filename;
		if (file.filename[file.filename.length() -1] != '/')
			root += '/';
		for (i = l->index.begin(); i != l->index.end(); i++)
		{
			index_filename = root + *i;
			if (!access(index_filename.c_str(), R_OK))
			{
				return i;
			}
		}
	}
	i = l->index.end();
	return i;
}

void Server::pending_response(int fd)
{
	ssize_t			tmp = 0;
	ssize_t			bytes = 0;
	File			&file = pending_responses[fd];
	const char 		*buff;

	if (file.is_head)
		buff = client_map[fd].write_buffer.c_str();
	else
		buff = file.buff;
	if (file.bytes_sent < file.bytes_to_send)
	{
		tmp = send(fd, buff + file.bytes_sent, file.bytes_to_send - file.bytes_sent, MSG_NOSIGNAL);
		if (tmp == -1)
		{
			safe_close(fd);
			return ;
		}
		file.bytes_sent += tmp;
		return ;
	}
	if (file.is_error)
		safe_close(fd);
	else if (file.is_autoindex)
	{
		list_dir(file.filename, client_map[fd], file);
		file.bytes_to_send = client_map[fd].write_buffer.length();
		file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
		if (file.bytes_sent == -1)
		{
			safe_close(fd);
		}
		else if (file.d == NULL && file.bytes_to_send == file.bytes_sent)
		{
			if (client_map[fd].keep_alive)
				keep_alive(fd);
			else
				safe_close(fd);
		}
	}
	else if (file.is_reg)
	{
		client_map[fd].write_buffer.clear();
		if (file.is_head)
		{
			file.file = new(std::nothrow) std::ifstream;
			if (file.file == NULL)
			{
				pending_responses.erase(fd);
				throw 500;
			}
			file.file->open(file.filename.c_str());
			if (file.file->fail())
			{
				delete file.file;
				pending_responses.erase(fd);
				throw 500;
			}
			file.buff = new(std::nothrow) char[RESPONSE_BUFFER_SIZE];
			if (file.buff == NULL)
			{
				delete file.file;
				pending_responses.erase(fd);
				throw 500;
			}
			file.is_head = false;
		}
		file.file->read(file.buff, RESPONSE_BUFFER_SIZE);
		bytes = file.file->gcount();
		if (bytes <= 0)
		{
			if (client_map[fd].keep_alive)
				keep_alive(fd);
			else
				safe_close(fd);
			return ;
		}
		file.bytes_to_send = bytes;
		file.bytes_sent = send(fd, file.buff, bytes, MSG_NOSIGNAL);
		if (file.bytes_sent == -1)
		{
			safe_close(fd);
			return ;
		}
	}
	else
	{
		if (client_map[fd].keep_alive)
			keep_alive(fd);
		else
			safe_close(fd);
	}
}

void Server::sending_cgi_response(int fd)
{
	File 			file;
    std::string tmp_headers = client_map[fd].cgi_data.headers;
	size_t pos;

    file.is_reg = true;
	file.is_cgi = true;
	file.is_head = true;
	file.filename = client_map[fd].cgi_data.cgi_output;
	file.file_stat();
    if (!check_nph(client_map[fd].cgi_data.req_cgi_file))
	{
		pos = client_map[fd].cgi_data.headers.find("Content-Length");
		client_map[fd].write_buffer = client_map[fd].cgi_data.headers;
		if (pos == npos)
		{
			client_map[fd].write_buffer += "\r\nContent-Length: ";
			client_map[fd].write_buffer += itostring(file.size);
		}
		client_map[fd].write_buffer += "\r\n\r\n";
	}
	else
	{
		file.bytes_to_send = 0;
		file.bytes_sent = 0;
		pending_responses.insert(std::make_pair(fd, file));
		return ;
	}
	file.bytes_to_send = client_map[fd].write_buffer.length();
	file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
	if (file.bytes_sent == -1)
	{
        safe_close(fd);
		return ;
	}
	pending_responses.insert(std::make_pair(fd, file));
	return ;
}

void Server::start_sending_file(int fd, File &file, int status)
{
	file.is_reg = true;
	file.is_head = true;
	client_map[fd].write_buffer = "HTTP/1.0 "+ itostring(status) +" "+ http_status_text(status) +"\r\nContent-Type: "+ content_type(file.filename) +"\r\nContent-Length: ";
	client_map[fd].write_buffer += itostring(file.size);
	if (client_map[fd].keep_alive)
		client_map[fd].write_buffer += "\r\nConnection: keep-alive";
	client_map[fd].write_buffer += "\r\n\r\n";
	file.bytes_to_send = client_map[fd].write_buffer.length();
	file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
	if (file.bytes_sent == -1)
	{
		safe_close(fd);
		return ;
	}
	pending_responses.insert(std::make_pair(fd, file));
	return ;
}

void Server::write_events(int fd)
{
	File			file;
	Location		*l;
	std::vector <str>::iterator index_filename;

	if (client_map[fd].path == server_map[client_map[fd].server_fd].login_route && client_map[fd].method == "POST")
	{
		if (login(fd, file))
			return ;
		client_map[fd].method = "GET";
	}
	else if (client_map[fd].req_data.session_body && client_map[fd].path != server_map[client_map[fd].server_fd].login_route)
		throw 400;
	l = check_location(client_map[fd].server_fd, client_map[fd].path);
	if (l->login)
	{
		if (!login_required(fd, file))
		{
			return ;
		}
	}
	file.path = l->path;
	if (client_map[fd].method == "GET")
	{
		std::cout << "GET " << client_map[fd].path << std::endl;
		if (l && l->is_root)
		{
			file.filename = l->root + get_file_form_uri(l->path, client_map[fd].path, l->root);
			file.file_stat();
			if ((!file.is_dir && file.is_read))
			{
				start_sending_file(fd, file, 200);
				return ;
			}
			else if ((index_filename = valid_index(l, file)) != l->index.end())
			{
				client_map[fd].write_buffer = "HTTP/1.0 ";
				client_map[fd].write_buffer += "302" ; 
				client_map[fd].write_buffer += " Found\r\nLocation: ";
				if (client_map[fd].path[client_map[fd].path.length() - 1] != '/' && (*index_filename)[0] != '/')
				{
					client_map[fd].path += '/';
				}
				else if (client_map[fd].path[client_map[fd].path.length() - 1] == '/' && (*index_filename)[0] == '/')
				{
					client_map[fd].path = client_map[fd].path.substr(0, client_map[fd].path.length() - 1);
				}
				client_map[fd].write_buffer += client_map[fd].path + *index_filename;
				client_map[fd].write_buffer += "\r\n";
				if (client_map[fd].keep_alive)
					client_map[fd].write_buffer += "Connection: keep-alive\r\n";
				client_map[fd].write_buffer += "Content-Length: 0\r\n\r\n";
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
				if (file.bytes_sent == -1)
				{
					safe_close(fd);
					return ;
				}
				if (file.bytes_to_send == file.bytes_sent)
				{
					if (client_map[fd].keep_alive)
						keep_alive(fd);
					else
						safe_close(fd);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
			else if (file.is_dir && file.is_read && l->autoindex)
			{
				file.is_autoindex = true;
				client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: "+ size_of_all_links_in_autoindex(file.filename, client_map[fd].path);
				if (client_map[fd].keep_alive)
					client_map[fd].write_buffer += "\r\nConnection: keep-alive";
				client_map[fd].write_buffer +=  "\r\n\r\n";
				list_dir(file.filename, client_map[fd], file);
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
				if (file.bytes_sent == -1)
				{
					safe_close(fd);
					return ;
				}
				if (file.d == NULL && file.bytes_to_send == file.bytes_sent)
				{
					if (client_map[fd].keep_alive)
						keep_alive(fd);
					else
						safe_close(fd);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
			else if ((file.is && !file.is_read) || (file.is_dir && !l->autoindex && !l->is_index))
				throw 403;
			else
				throw 404;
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
			if (client_map[fd].keep_alive)
				client_map[fd].write_buffer += "\r\nConnection: keep-alive";
			client_map[fd].write_buffer += "\r\nContent-Length: 0\r\n\r\n";
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1)
			{
				safe_close(fd);
				return ;
			}
			if (file.bytes_to_send == file.bytes_sent)
			{
				if (client_map[fd].keep_alive)
					keep_alive(fd);
				else
					safe_close(fd);
				return ;
			}
			pending_responses.insert(std::make_pair(fd, file));
			return ;
		}
		else
			throw 404;
	}
	else if (client_map[fd].method == "DELETE")
	{
		std::cout << "DELETE " << client_map[fd].path << std::endl;
		if (l && l->is_root)
		{
			file.filename = l->root + get_file_form_uri(l->path, client_map[fd].path, l->root);
			file.file_stat();
			if (!file.is_dir && file.is_write)
			{
				if (remove(file.filename.c_str()))
					throw 500;
				client_map[fd].write_buffer = "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 7";
				if (client_map[fd].keep_alive)
					client_map[fd].write_buffer += "\r\nConnection: keep-alive";
				client_map[fd].write_buffer += "\r\n\r\nDELETED";
				file.bytes_to_send = client_map[fd].write_buffer.length();
				file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
				if (file.bytes_sent == -1)
				{
					safe_close(fd);
					return ;
				}
				if (file.bytes_to_send == file.bytes_sent)
				{
					if (client_map[fd].keep_alive)
						keep_alive(fd);
					else
						safe_close(fd);
					return ;
				}
				pending_responses.insert(std::make_pair(fd, file));
				return ;
			}
			else if (file.is)
				throw 403;
			else
				throw 404;
		}
	}
	else if (client_map[fd].method == "POST")
	{
		std::cout << "POST " << client_map[fd].path << std::endl;
		if (l && l->is_root)
		{
			client_map[fd].write_buffer = "HTTP/1.0 201 Created\r\nContent-Type: text/plain";
			if (client_map[fd].keep_alive)
				client_map[fd].write_buffer += "\r\nConnection: keep-alive";
			client_map[fd].write_buffer += "\r\n\r\n";
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1)
			{
				safe_close(fd);
				return ;
			}
			if (file.bytes_to_send == file.bytes_sent)
			{
				if (client_map[fd].keep_alive)
					keep_alive(fd);
				else
					safe_close(fd);
				return ;
			}
			pending_responses.insert(std::make_pair(fd, file));
			return ;
		}
		else
			throw 404;
	}
	throw 400;
}

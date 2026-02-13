#include <iomanip>
#include <ctime>
#include "../Webserv.hpp"

/*
	void Server::tokens_expiration()
	{
		time_t timestamp = time(NULL);	
		time_t diff_min;

		for (size_t i  = 0; i < tokkens.size(); i++)
		{
			diff_min = (timestamp - tokkens[i].timestamp) / 60;
			if (diff_min >= TOKEN_EXP_MIN)
			{
				std::cout << "TOKKEN DELETED" << std::endl;
				tokkens.erase(tokkens.begin() + i);
			}
		}
	}
*/

bool Server::login(int fd, File &file)
{
	(void)fd;
	std::vector <str>	arr;
	str					key;
	str					username;
	str					password;
	size_t				pos;

	if (!client_map[fd].req_data.session_body || client_map[fd].req_data.is_upload)
		throw 400;
	split(arr, client_map[fd].req_data.read_buffer, "&");
	if (arr.size() != 2)
		throw 400;
	pos = arr[0].find("=");
	if (pos == npos)
		throw 400;
	key = arr[0].substr(0, pos);
	username = arr[0].substr(pos + 1);
	if (key != "username")
		throw 400;
	pos = arr[1].find("=");
	if (pos == npos)
		throw 400;
	key = arr[1].substr(0, pos);
	password = arr[1].substr(pos + 1);
	if (key != "password")
		throw 400;
	if (users.find(username) != users.end())
	{
		if (users[username] == password)
		{
			client_map[fd].write_buffer = "HTTP/1.0 ";
			client_map[fd].write_buffer += "302" ; 
			client_map[fd].write_buffer += " Found\r\nLocation: ";
			if (!server_map[client_map[fd].server_fd].login_reder.empty())
				client_map[fd].write_buffer += server_map[client_map[fd].server_fd].login_reder;
			else
				client_map[fd].write_buffer += "/";
			client_map[fd].write_buffer += "\r\n";
			if (client_map[fd].keep_alive)
				client_map[fd].write_buffer += "Connection: keep-alive\r\n";
			key = "session_token";
			password = new_tokken().tk;
			set_cookie(fd, key, password);
			client_map[fd].write_buffer += "Content-Length: 0\r\n\r\n";
			file.bytes_to_send = client_map[fd].write_buffer.length();
			file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
			if (file.bytes_sent == -1)
			{
				safe_close(fd);
				return true;
			}
			if (file.bytes_to_send == file.bytes_sent)
			{
				if (client_map[fd].keep_alive)
					keep_alive(fd);
				else
					safe_close(fd);
				return true;
			}
			pending_responses.insert(std::make_pair(fd, file));
			return true;
		}
	}
	return false;
}

bool Server::login_required(int fd, File &file)
{
	str			token;
	Location	*login_location;
	
	if (server_map[client_map[fd].server_fd].login_route.empty())//// <<<---------------- remove;
		server_map[client_map[fd].server_fd].login_route = "/login";
	token = get_cookie_value(fd, "session_token");
	if (token_validity(token))
		return  true;
	else
	{
		login_location = check_location(client_map[fd].server_fd ,server_map[client_map[fd].server_fd].login_route);
		if (login_location->login)
			throw 500;
		client_map[fd].write_buffer = "HTTP/1.0 ";
		client_map[fd].write_buffer += "302" ; 
		client_map[fd].write_buffer += " Found\r\nLocation: ";
		if (!server_map[client_map[fd].server_fd].login_route.empty())
			client_map[fd].write_buffer += server_map[client_map[fd].server_fd].login_route;
		else
			client_map[fd].write_buffer += "/login";
		client_map[fd].write_buffer += "\r\n";
		if (client_map[fd].keep_alive)
			client_map[fd].write_buffer += "Connection: keep-alive\r\n";
		client_map[fd].write_buffer += "Content-Length: 0\r\n\r\n";
		file.bytes_to_send = client_map[fd].write_buffer.length();
		file.bytes_sent = send(fd, client_map[fd].write_buffer.c_str(), client_map[fd].write_buffer.length(), MSG_NOSIGNAL);
		if (file.bytes_sent == -1)
		{
			safe_close(fd);
			return false;
		}
		if (file.bytes_to_send == file.bytes_sent)
		{
			if (client_map[fd].keep_alive)
				keep_alive(fd);
			else
				safe_close(fd);
			return false;
		}
		pending_responses.insert(std::make_pair(fd, file));
	}
	return false;
}

str base16(int num)
{
	std::stringstream ss;

	ss << std::hex << num;
	return ss.str();
}

str get_random_tokken()
{
	str tokken;
	unsigned char buff[16];
	int fd;
	ssize_t ret;

	fd = open("/dev/urandom", O_RDONLY);
	if (fd < 0)
		throw 500;
	ret = read(fd, buff, 16);
	if (ret <= 0)
	{
		close(fd);
		throw 500;
	}
	close(fd);
	for (int i = 0; i < 16; i++)
		tokken += base16(buff[i]);
	return (tokken);
}

bool Server::token_validity(str tokken)
{
	time_t diff_min;

	if (tokken.empty())
		return false;
	for (size_t i = 0; i < tokkens.size(); i++)
	{
		if (tokkens[i].tk == tokken)
		{
			diff_min = (std::time(NULL) - tokkens[i].timestamp) / 60;
			if (diff_min >= TOKEN_EXP_MIN)
			{
				tokkens.erase(tokkens.begin() + i);
				return false;
			}
			return true;
		}
	}
	return false;
}

Token Server::new_tokken()
{
	Token token;

	tokkens.push_back(token);
	return token;
}

void Server::set_cookie(int fd, str &key, str &val)
{
	client_map[fd].write_buffer += "Set-Cookie: "+key+"="+val+"\r\n";
}

str Server::get_cookie_value(int fd, str cookie)
{
	std::vector <str> cookies_vec;
	str key;
	str value;
	size_t eq_pos;

	if (client_map[fd].headers.find("cookie") != client_map[fd].headers.end())
	{
		split(cookies_vec, client_map[fd].headers["cookie"], ";");
		std::vector <str>::iterator it;
		for (it = cookies_vec.begin(); it != cookies_vec.end(); it++)
		{
			
			eq_pos = it->find('=');
			key = it->substr(0, eq_pos);
			key = trim(key);
			value = it->substr(eq_pos + 1);
			value = trim(value);
			if (key == cookie)
				return value;
		}
	}
	return value;
}

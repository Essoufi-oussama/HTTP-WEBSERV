#include <iomanip>
#include "../Webserv.hpp"

/*
	get body
	search for username and check if the password is right
	if is right
		set_cookie : session_tokken=dsfsfsddsf15454dsf45fds
		and redirect to 
	else
		nothing happens
*/

void Server::login(int fd, File &file)
{
	(void)fd;
	str					body = "username=aymane&password=password";
	std::vector <str>	arr;
	str					key;
	str					username;
	str					password;
	size_t				pos;

	
	split(arr, body, "&");
	if (arr.size() > 2)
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
			client_map[fd].write_buffer += "/"; // <-- !!! NEED TO BE CHANGED TO server->login_redirect !!!
			if (client_map[fd].keep_alive)
				client_map[fd].write_buffer += "\r\nConnection: keep-alive\r\n";
			key = "session_token";
			password = new_tokken();
			set_cookie(fd, key, password);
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
			}
	}
	
}

bool Server::login_required(int fd, File &file, Location *l)
{
	str token;
	
	token = get_cookie_value(fd, "session_token");
	if (token_validity(token) || l->login)
		return  true;
	else
	{
		client_map[fd].write_buffer = "HTTP/1.0 ";
		client_map[fd].write_buffer += "302" ; 
		client_map[fd].write_buffer += " Found\r\nLocation: ";
		client_map[fd].write_buffer += server_map[client_map[fd].server_fd].is_login_route;
		if (client_map[fd].keep_alive)
			client_map[fd].write_buffer += "\r\nConnection: keep-alive\r\n";
		client_map[fd].write_buffer += "\r\nContent-Length: 0\r\n\r\n";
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

	fd = open("/dev/urandom", O_RDONLY);
	read(fd, buff, 16);
	close(fd);
	for (int i = 0; i < 16; i++)
		tokken += base16(buff[i]);
	return (tokken);
}

bool Server::token_validity(str tokken)
{
	if (tokken.empty())
		return false;
	for (size_t i = 0; i < tokkens.size(); i++)
	{
		if (tokkens[i] == tokken)
			return true;
	}
	return false;
}

str Server::new_tokken()
{
	str tok = get_random_tokken();

	tokkens.push_back(tok);
	return tok;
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
		split(cookies_vec, client_map[fd].headers["cookie"], "; ");
		std::vector <str>::iterator it;
		for (it = cookies_vec.begin(); it != cookies_vec.end(); it++)
		{
			
			eq_pos = it->find('=');
			key = it->substr(0, eq_pos);
			value = it->substr(eq_pos + 1);
			if (key == cookie)
				return value;
		}
	}
	return value;
}

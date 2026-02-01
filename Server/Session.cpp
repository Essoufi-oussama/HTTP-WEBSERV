#include <iomanip>
#include "../Webserv.hpp"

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

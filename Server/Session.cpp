#include "../Webserv.hpp"

// key =       val 
void Server::get_cookie(int fd, str cookie)
{
	std::vector <str> cookies_vec;

	(void)cookie;
	if (client_map[fd].headers.find("cookie") != client_map[fd].headers.end())
	{
		split(cookies_vec, client_map[fd].headers["cookie"], "; ");
		std::vector <str>::iterator it;
		for (it = cookies_vec.begin(); it != cookies_vec.end(); it++)
		{
			str key;
			str value;
			size_t eq_pos;
			eq_pos = it->find('=');
			key = it->substr(0, eq_pos);
			value = it->substr(eq_pos + 1);
			std::cout << "key = " << key << " value = " << value << std::endl;
		}
	}
}
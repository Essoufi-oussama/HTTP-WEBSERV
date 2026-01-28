#include "../Webserv.hpp"

/* idea:
	* store session cookies in disk
	* when user log in bring his cookie to memory
		+ store just first 1000 cookie in memory
		+ check if cookie is in memory then check if it is in storage
			+ if not found set cookies
*/

void Server::set_cookie(int fd, str cookie)
{
	client_map[fd].write_buffer += "Set-Cookie: " + cookie + "\r\n";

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
				break ;
		}
		if (cookies.find(cookie) != cookies.end())
		{
			str signature;
			str real_val;
			real_val = value.substr(0, cookies[cookie].val.length());
			signature = value.substr(cookies[cookie].val.length());
			if (signature != cookies[cookie].signature || real_val != cookies[cookie].val)
			{
			}
		}
	}
}

#include "../Webserv.hpp"


int Server::cgi(int fd)
{
    ClientData client = client_map[fd];
    Location *loc = check_location(fd);
    if (!loc)
        throw 404;
}
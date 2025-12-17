#ifndef WEBSERV_HPP
#define WEBSERV_HPP


class Webserv
{
    public:
        Webserv(int ac, char **av);
        ~Webserv();
        Webserv(const Webserv &obj);
        Webserv &operator=(const Webserv &obj);
};

#endif
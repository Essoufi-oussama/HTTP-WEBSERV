#include "Webserv.cpp"


int main(int ac, char **av)
{
    try
    {
        Webserv webserv(ac, av);
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    return 0;
}
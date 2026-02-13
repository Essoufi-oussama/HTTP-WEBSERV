#include "Webserv.cpp"

int main(int ac, char **av)
{
	signal(SIGPIPE, SIG_IGN);
    try
    {
        Parser config(ac, av);
        std::vector<Server_data>& servers = config.servers;
        Server server(servers);
        server.run();
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
    
}
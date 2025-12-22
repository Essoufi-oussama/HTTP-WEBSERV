#include "Parser.hpp"

void Parser::init(int ac, char **av)
{
    std::string tmp;
    if (ac > 2)
        throw std::runtime_error("Webserv: Too many arguments");
    else if (ac < 2)
        throw std::runtime_error("Webserv: please provide a config file");
    config_file.open(av[1]);
    filename = av[1];
    if (!config_file.is_open())
        throw std::runtime_error("Webserv: failed to open \"" + filename + "\": " + strerror(errno));
    // std::getline(config_file, content, '\0');
    while (std::getline(config_file, tmp))
        lines.push_back(trim(tmp));
    size_t i = 0;
    while ((i < lines.size()) && lines[i].empty())
        i++;
    if (!lines.size() || i >= lines.size())
        throw std::runtime_error("Webserv: empty file or failed to read : " + filename);
}

static bool check_opening(std::vector<std::string>& lines, size_t i)
{
    i++;
    if (i < lines.size())
    {
        std::string tmp = lines[i++];
        while (i < lines.size() && tmp.empty())
            tmp = lines[i++];
        if (i > lines.size() || (tmp[0] != '{' && tmp[0] != ';'))
            return 1;
        return 0;
    }
    else
        return 1; 
}

void Parser::syntax_check()
{
    std::stack<char> tmp;
    std::string tmp_str;
    for (size_t i = 0; i < lines.size(); i++)
    {
        tmp_str = lines[i];
        if (!tmp_str.empty())
        {
            for (size_t j = 0; j < tmp_str.size(); j++)
            {
                if (tmp_str[j] == '{')
                    tmp.push(tmp_str[j]);
                else if (tmp_str[j] == '}')
                {
                    if (!tmp.size())
                        throw std::runtime_error("Webserv: unexpected \"}\" in " + filename);
                    else
                        tmp.pop();
                }

            }
            if ((*tmp_str.rbegin() != ';' && *tmp_str.rbegin() != '{' && *tmp_str.rbegin() != '}'))
            {
                if (check_opening(lines, i))
                    throw std::runtime_error("Webserv: unexpected end of line, expecting \";\" in " + filename);
            }
        }
    }
    if (tmp.size())
        throw std::runtime_error("Webserv: unexpected end of file, expecting \"}\" in " + filename);
}

void    Parser::add_location(Server& srv, size_t &i)
{
    Location loc;
    size_t pos = 0;
    while ((pos + i) < tokens.size() && tokens[i + pos].find("{") == std::string::npos)
        pos++;
    if (pos > 2 || pos == 0)
        throw std::runtime_error("Webserv: directive \"location\" has invalid path " + tokens[i + pos] + " in " + filename);
    if (*(tokens[i + pos].end() - 1) != '{' && tokens[i + pos] != "{") 
        throw std::runtime_error("Webserv: directive \"location\" has no opening \"{\" in " + filename);
    i++;
    if (pos == 1)
    {
        size_t curlybarce = tokens[i].find("{");
        if (curlybarce != std::string::npos)
            tokens[i].erase(tokens[i].begin() + curlybarce);
    }
    loc.add_path(tokens[i++]);
    if (srv.locations.find(loc.path) != srv.locations.end())
        throw std::runtime_error("Webserv: location with the same path already exist");
    if (tokens[i] == "{")
        i++;
    if (tokens[i] == "}")
        throw std::runtime_error("Webserv: empty \"location\" directive");
    while (i < tokens.size() && tokens[i] != "}")
    {
        if (tokens[i][0] == ';' && tokens[i].size() != 1)
            tokens[i].erase(tokens[i].begin());
        if (tokens[i] == "autoindex")
        {
            if (loc.is_autoindex)
                throw std::runtime_error("Webserv: dublicated \"autoindex\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid autoindex directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != std::string::npos)
                state.erase(state.begin() + simicolon);
            if (state != "on" && state != "off")
                throw std::runtime_error("Webserv:  invalid autoindex directive '" + state + "' (expected: on or off)");
            loc.autoindex = (state == "on");
            loc.is_autoindex = true;
        }
        else if (tokens[i] == "allowed_methods")
        {
            if (loc.is_methods)
                throw std::runtime_error("Webserv: dublicated \"allowed_methods\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if ((args < 1 || args > 3) && (args != 4 && tokens[args][0] != ';'))
                throw std::runtime_error("Webserv: invalid allowed_methods directive (expected: GET, POST, DELETE)");
            i++;
            while (args)
            {
                if (tokens[i][0] == ';' && tokens[i].size() != 1)
                    break;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != std::string::npos)
                    state.erase(state.begin() + simicolon);
                if (state == "GET" || state == "POST" || state == "DELETE")
                    loc.add_method(state);
                else if (state.empty())
                    ;
                else
                    throw std::runtime_error("Webserv:  invalid allowed_methods directive (expected: GET POST DELETE)");
                i++;
                args--;
            }
            loc.is_methods = true;
            i--;
        }
        else if (tokens[i] == "index")
        {
            if (loc.is_index)
                throw std::runtime_error("Webserv: dublicated \"index\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid index directive (empty index)");
            while (args)
            {
                args--;
                i++;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != std::string::npos)
                    state.erase(state.begin() + simicolon);
                loc.index.push_back(state);
            }
            loc.is_index = true;
        }
        else if (tokens[i] == "root")
        {
            if (loc.is_root)
                throw std::runtime_error("Webserv: dublicated \"root\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid root directive (empty index)");
            else if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid root directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != std::string::npos)
                state.erase(state.begin() + simicolon);
            if (state[0] != '/')
                throw std::runtime_error("Webserv:  invalid root directive (expected: on or off)");
            loc.root = state;
            loc.is_root = true;
        }
        else if (tokens[i] == "{");
        else if (tokens[i] == ";");
        else
            throw std::runtime_error("Webserv : unknown directive \"" + tokens[i] + "\" in " + filename);
        i++;
    }
    if (loc.index.size() == 0)
        loc.index.push_back("/");
    if (loc.accpeted_methods.size() == 0)
        loc.accpeted_methods.push_back(GET);
    if (loc.root.empty())
    {
        if (srv.root.empty())
            throw std::runtime_error("Webserv: root is not specified");
        loc.root = srv.root;
    }
    srv.locations[loc.path] = loc;
}

void Parser::server_parse(size_t& i)
{
    Server srv;
    int flag = 0;
    size_t sm_pos = tokens[i].find("{");
    if (sm_pos != std::string::npos && sm_pos == tokens[i].size() - 1)
        flag++;
    if ((i + 1) < tokens.size())
        i++;
    if ((flag == 0 && tokens[i][0] != '{') || (i + 1) > tokens.size())
        throw std::runtime_error("Webserv: directive \"server\" has no opening \"{\" in " + filename);
    if (!flag)
        i++;
    if (tokens[i] == "}")
        throw std::runtime_error("Webserv: empty server directive");
    while (i < tokens.size() && tokens[i] != "}")
    {
        if (tokens[i][0] == ';' && tokens[i].size() != 1)
            tokens[i].erase(tokens[i].begin());
        if (tokens[i] == "listen")
        {
            if (srv.is_listen)
                throw std::runtime_error("Webserv: dublicated \"listen\" in \"server\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (args != 1 && (args != 2 && tokens[args][0] != ';'))
                throw std::runtime_error("Webserv:  invalid listen directive '" + tokens[i] + "' (expected format: host:port)");
            i++;
            size_t colon = tokens[i].find(":");
            if (colon != std::string::npos)
            {
                if (tokens[i].find(":", colon + 1) != std::string::npos)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                std::vector<std::string> int_port;
                split(int_port, tokens[i], ":");
                if (int_port.size() > 2)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                else
                {
                    srv.get_host(int_port[0], filename);
                    srv.get_port(int_port[1], filename);
                }
            }
            else
                srv.get_port(tokens[i], filename);
            srv.is_listen = true;
        }
        else if (tokens[i] == "location")
        {
            if (tokens[i] != "location" && tokens[i] != "location{")
                throw std::runtime_error("Webserv : unknown directive " + tokens[i] + " in " + filename);
            add_location(srv, i);
        }
        else if (tokens[i] == "root")
        {
            if (srv.is_root)
                throw std::runtime_error("Webserv: dublicated \"root\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == std::string::npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid root directive (empty index)");
            else if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid root directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != std::string::npos)
                state.erase(state.begin() + simicolon);
            if (state[0] != '/')
                throw std::runtime_error("Webserv:  invalid root directive (expected: on or off)");
            srv.root = state;
            srv.is_root = true;
        }
        else if (tokens[i] == ";");
        else
            throw std::runtime_error("Webserv : unknown directive \"" + tokens[i] + "\" in " + filename);
        if (!(tokens[i][0] == ';' && tokens[i].size() != 1))
            i++;
    }
    servers.push_back(srv);
}

void  Parser::parsing()
{
    for (size_t i = 0; i < lines.size(); i++)
    {
        std::vector<std::string> tmp;
        if (!lines[i].empty())
        {
            split(tmp, lines[i], " ");
            for (size_t j = 0; j < tmp.size(); j++)
                tokens.push_back(tmp[j]);
        }
    }
    // for (const auto& it: tokens)
    // {
    //     std::cout << "[" << it << "]";
    // }
    // std::cout << std::endl;
    for (size_t i = 0; i < tokens.size(); i++)
    {
        // std::cout << lines[i] << std::endl;
        if (tokens[i] != "server" && tokens[i] != "server{")
            throw std::runtime_error("Webserv : unknown directive " + tokens[i] + " in " + filename);
        else
            server_parse(i);
    }
}

// Helper function to convert enum to string
// Helper function to convert enum to string
std::string method_to_string(methods method)
{
    switch (method)
    {
        case GET: 
            return "GET";
        case POST: 
            return "POST";
        case DELETE:
            return "DELETE";
        default: 
            return "UNKNOWN";
    }
}

// Print a single Location
void print_location_info(const std::string& path, const Location& location)
{
    std::cout << "  Location: " << path << std::endl;
    std::cout << "    Index: ";
    for(const auto& it : location.index)
        std::cout << it << " ";
    std::cout << "    Reder:  " << (location.reder.empty() ? "(none)" : location.reder) << std::endl;
    std::cout << "    root: " << location.root << std::endl;
    std::cout << "    Autoindex: " << (location.autoindex ? "on" : "off") << std::endl;
    std::cout << "    path: " << location.path << std::endl;
    
    std::cout << "    Accepted Methods: ";
    if (location. accpeted_methods.empty()) {
        std::cout << "(none)";
    } else {
        for (size_t i = 0; i < location. accpeted_methods.size(); i++)
        {
            std::cout << method_to_string(location.accpeted_methods[i]);
            if (i < location.accpeted_methods.size() - 1)
                std::cout << ", ";
        }
    }
    std::cout << std::endl;
}

// Print a single Server
void print_server_info(const Server& server)
{
    std::cout << "Port: " << server.port << std::endl;
    std::cout << "Host: " << server. host << std::endl;
    
    // Print error pages
    std::cout << "Error Pages:" << std:: endl;
    if (server. err_pages.empty()) {
        std::cout << "  (none)" << std::endl;
    } else {
        for (std::map<int, std:: string>::const_iterator it = server.err_pages.begin();
             it != server.err_pages.end(); ++it)
        {
            std::cout << "  " << it->first << " -> " << it->second << std::endl;
        }
    }
    
    // Print locations
    std::cout << "Locations:" << std::endl;
    if (server.locations.empty()) {
        std::cout << "  (none)" << std::endl;
    } else {
        for (std::map<std::string, Location>::const_iterator it = server. locations.begin();
             it != server.locations.end(); ++it)
        {
            print_location_info(it->first, it->second);
        }
    }
}

// Print all servers
void print_all_servers(const std:: vector<Server>& servers)
{
    std::cout << "\n================ ALL SERVERS ================" << std::endl;
    std:: cout << "Total servers: " << servers.size() << std::endl;
    std::cout << "=============================================\n" << std::endl;
    
    for (size_t i = 0; i < servers.size(); i++)
    {
        std::cout << "========== Server #" << (i + 1) << " ==========" << std::endl;
        print_server_info(servers[i]);
        std::cout << std::endl;
    }
}

Parser::Parser(int ac, char **av)
{
    init(ac, av);
    syntax_check();
    parsing();
    // for (const auto &it : lines)
    //     std::cout << "[" << it << "]" << std::endl;
    // for(const auto &it: servers)
    // {
    //     struct addrinfo hints, *res;
    //     memset(&hints, 0, sizeof hints);
    //     hints.ai_flags = 0;
    //     hints.ai_family = AF_INET;
    //     hints.ai_socktype = SOCK_STREAM;
    //     hints.ai_protocol = IPPROTO_TCP;

    //     std::cout << getaddrinfo(it.host.c_str(), NULL, &hints, &res) << std::endl;
    //     std::cout << it.host << " || " << it.port << " autoindex: " << it.autoindex << std::endl;
    // }
    print_all_servers(servers);
}
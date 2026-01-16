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
            if (tmp_str.find("{;") != npos || tmp_str.find("};") != npos || tmp_str.find(";{") != npos)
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

void    Parser::add_location(Server_data& srv, size_t &i)
{
    Location loc;
    size_t pos = 0;
    while ((pos + i) < tokens.size() && tokens[i + pos].find("{") == npos)
        pos++;
    if (pos > 2 || pos == 0)
        throw std::runtime_error("Webserv: directive \"location\" has invalid path " + tokens[i + pos] + " in " + filename);
    if (*(tokens[i + pos].end() - 1) != '{' && tokens[i + pos] != "{") 
        throw std::runtime_error("Webserv: directive \"location\" has no opening \"{\" in " + filename);
    i++;
    if (pos == 1)
    {
        size_t curlybarce = tokens[i].find("{");
        if (curlybarce != npos)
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
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid autoindex directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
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
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if ((args < 1 || args > 3) && (args == 4 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv: invalid allowed_methods directive (expected: GET, POST, DELETE)");
            i++;
            if (tokens[i] == ";")
                throw std::runtime_error("Webserv: empty allowed_methods directive (expected: GET, POST, DELETE)");
            while (args)
            {
                if (tokens[i][0] == ';' && tokens[i].size() != 1)
                    break;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != npos)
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
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args || (args == 1 && tokens[i + args] == ";"))
                throw std::runtime_error("Webserv: invalid index directive (empty index)");
            while (args)
            {
                args--;
                i++;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != npos)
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
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid root directive (empty root)");
            else if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv: invalid root directive");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (state[0] != '/' || state.find("//") != npos)
                throw std::runtime_error("Webserv: invalid root directive");
            loc.root = state;
            loc.is_root = true;
        }
        else if (tokens[i] == "return")
        {
            if (loc.is_return)
                throw std::runtime_error("Webserv: dublicated \"return\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args < 2 || args > 4)
                throw std::runtime_error("Webserv:  invalid \"return\" directive");
            if (args == 4 && tokens[args + i][0] != ';')
                throw std::runtime_error("Webserv:  invalid \"return\" directive");
            i++;
            if (!check_digit(tokens[i]))
                throw std::runtime_error("Webserv: invalid error code in \"return\" directive");
            else
            {
                long redr_code = std::atol(tokens[i].c_str());
                i++;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != npos)
                    state.erase(state.begin() + simicolon);
                if (redr_code != 301 && redr_code != 302)
                    throw std::runtime_error("Webserv: invalid error code in \"return\" directive");
                if (state.find("//") != npos)
                    throw std::runtime_error("Webserv: invalid path in return directive");
                loc.reder = std::make_pair(redr_code, state);
                loc.is_return = true;
            }
        }
        else if (tokens[i] == "cgi")
        {
            if (loc.is_cgi)
                throw std::runtime_error("Webserv: dublicated \"cgi\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid cgi directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (state != "on" && state != "off")
                throw std::runtime_error("Webserv:  invalid cgi directive '" + state + "' (expected: on or off)");
            loc.cgi = (state == "on");
            loc.is_cgi = true;
        }
        else if (tokens[i] == "upload")
        {
            if (loc.is_upload)
                throw std::runtime_error("Webserv: dublicated \"upload\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid upload directive (expected: on or off)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (state != "on" && state != "off")
                throw std::runtime_error("Webserv:  invalid upload directive '" + state + "' (expected: on or off)");
            loc.upload = (state == "on");
            loc.is_upload = true;
        }
        else if (tokens[i] == "upload_location")
        {
            if (loc.is_upload_location)
                throw std::runtime_error("Webserv: dublicated \"upload_location\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid upload_location directive (empty upload-location)");
            else if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid upload_location directive");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (state[0] != '/' || state.find("//") != npos)
                throw std::runtime_error("Webserv:  invalid upload_location directive");
            loc.upload_location = state;
            loc.is_upload_location = true;
        }
        else if (tokens[i] == "allowed_exe")
        {
            if (loc.is_allowed_exe)
                throw std::runtime_error("Webserv: dublicated \"allowed_exe\" in \"location\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args || (args == 1 && tokens[i + args] == ";"))
                throw std::runtime_error("Webserv: invalid allowed_exe directive (empty allowed_exe)");
            while (args)
            {
                args--;
                i++;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != npos)
                    state.erase(state.begin() + simicolon);
                if (state[0] != '.')
                    throw std::runtime_error("Webserv: not valid extention in \"allowed_exe\" directive");
                loc.allowed_exe.push_back(state);
            }
            loc.is_allowed_exe = true;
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
        loc.accpeted_methods.push_back("GET");
    if (loc.root.empty() && !loc.is_return)
        throw std::runtime_error("Webserv: root in \"location " + loc.path +"\" is not specified");
    if (loc.is_return && (loc.is_autoindex || loc.is_cgi || loc.is_index || loc.is_methods || loc.is_root || loc.is_upload || loc.is_upload_location))
        throw std::runtime_error("Webserv: invalid return in \"location\" directive");
    srv.locations[loc.path] = loc;
}

void    Parser::check_size(Server_data& srv, std::string size)
{
    char last_char = *(size.end() - 1);

    if (isdigit(last_char))
        throw std::runtime_error("Webserv:  invalid value in \"client_max_body_size\" directive");
    else
    {
        std::string tmp = size;
        tmp.erase(tmp.end() - 1);
        if (!check_digit(tmp))
            throw std::runtime_error("Webserv:  invalid value in \"client_max_body_size\" directive");
        long t_cmbs = std::atol(tmp.c_str());
        if (t_cmbs <= 0 || t_cmbs >= 1073741824000)
            throw std::runtime_error("Webserv:  invalid value in \"client_max_body_size\" directive");
        if (last_char == 'k' || last_char == 'K')
            srv.cmbs = t_cmbs * 1024;
        else if (last_char == 'M' || last_char == 'm')
            srv.cmbs = t_cmbs * 1024 * 1024;
        else if (last_char == 'G' || last_char == 'g')
            srv.cmbs = t_cmbs * 1024 * 1024 * 1024;
        else
            throw std::runtime_error("Webserv:  invalid unit int \"client_max_body_size\" directive");
    }
}

void Parser::server_parse(size_t& i)
{
    Server_data srv;
    int flag = 0;
    size_t sm_pos = tokens[i].find("{");
    if (sm_pos != npos && sm_pos == tokens[i].size() - 1)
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
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args != 1 && (args == 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid listen directive '" + tokens[i] + "' (expected format: host:port)");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            size_t colon = state.find(":");
            if (srv.is_listen)
                srv.host_port.push_back(state);
            else if (colon != npos)
            {
                if (*state.begin() == ':' || *(state.end() - 1) == ':')
                    throw std::runtime_error("Webserv:  invalid listen directive '" + state + "' (expected format: host:port)");
                if (state.find(":", colon + 1) != npos)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                std::vector<std::string> int_port;
                split(int_port, state, ":");
                if (int_port.size() > 2)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                else
                {
                    srv.get_host(int_port[0], filename);
                    srv.get_port(int_port[1], filename);
                }
            }
            else
            {
                srv.get_port(state, filename);
                std::cout << srv.host << " " << srv.port + "\n";
            }
            srv.is_listen = true;
        }
        else if (tokens[i] == "location")
        {
            if (tokens[i] != "location" && tokens[i] != "location{")
                throw std::runtime_error("Webserv : unknown directive " + tokens[i] + " in " + filename);
            add_location(srv, i);
        }
        else if (tokens[i] == "client_max_body_size")
        {
            if (srv.is_cmbs)
                throw std::runtime_error("Webserv: dublicated \"client_max_body_size\" in \"server\" directive");
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid client_max_body_size directive");
            else if (args != 1 && (args != 2 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid client_max_body_size directive");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (!check_digit(state))
                check_size(srv, state);
            else
            {
                long t_cmbs = std::atol(state.c_str());
                if (t_cmbs <= 0)
                    throw std::runtime_error("Webserv: invalid value in \"client_max_body_size\" directive");
                srv.cmbs = t_cmbs;
            }
            srv.is_cmbs = true;
        }
        else if (tokens[i] == "error_page")
        {
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (!args)
                throw std::runtime_error("Webserv: invalid \"error_page\" directive");
            else if (args != 2 && (args != 3 && tokens[args + i][0] != ';'))
                throw std::runtime_error("Webserv:  invalid \"error_page\" directive");
            i++;
            if (!check_digit(tokens[i]))
                throw std::runtime_error("Webserv: invalid error code in \"error_page\" directive");
            else
            {
                long err_code = std::atol(tokens[i].c_str());
                if ((err_code < 400 || err_code > 405) && err_code != 408 && err_code != 413 && err_code != 500)
                    throw std::runtime_error("Webserv: invalid error code in \"error_page\" directive");
                i++;
                std::string state = tokens[i];
                size_t simicolon = state.find(";");
                if (simicolon != npos)
                    state.erase(state.begin() + simicolon);
                srv.err_pages[err_code] = state;
            }
        }
        else if (tokens[i] == "cgi_exe_path")
        {
            size_t args = 0;
            while ((args + i) < tokens.size() && tokens[i + args].find(";") == npos)
                args++;
            if (args < 2 || args > 4)
                throw std::runtime_error("Webserv:  invalid \"cgi_exe_path\" directive");
            if (args == 4 && tokens[args + i][0] != ';')
                throw std::runtime_error("Webserv:  invalid \"cgi_exe_path\" directive");
            i++;
            std::string exe = tokens[i];
            if (exe[0] != '.')
                throw std::runtime_error("Webserv: invalid \"cgi_exe_path\" extention : " + exe);
            if (srv.cgi_exe_path.find(exe) != srv.cgi_exe_path.end())
                throw std::runtime_error("Webserv: two or more \"cgi_exe_path\" directive with the same extention");
            i++;
            std::string state = tokens[i];
            size_t simicolon = state.find(";");
            if (simicolon != npos)
                state.erase(state.begin() + simicolon);
            if (state.find('"') == npos && state.find("//") != npos)
                throw std::runtime_error("Webserv: invalid path in \"cgi_exe_path\" directive");
            srv.cgi_exe_path[exe] = state;
        }
        else if (tokens[i] == ";");
        else
            throw std::runtime_error("Webserv : unknown directive \"" + tokens[i] + "\" in " + filename);
        if (!(tokens[i][0] == ';' && tokens[i].size() != 1))
            i++;
    }
    host_port.insert(srv.host + ":" + srv.port);
    servers.push_back(srv);
    if (srv.host_port.size())
    {
        for (size_t i = 0; i < srv.host_port.size(); i++)
        {
            Server_data tmp(srv);
            size_t colon = srv.host_port[i].find(":");
            if (colon != npos)
            {
                if (*srv.host_port[i].begin() == ':' || *(srv.host_port[i].end() - 1) == ':')
                    throw std::runtime_error("Webserv:  invalid listen directive '" + srv.host_port[i] + "' (expected format: host:port)");
                if (srv.host_port[i].find(":", colon + 1) != npos)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                std::vector<std::string> int_port;
                split(int_port, srv.host_port[i], ":");
                if (int_port.size() > 2)
                    throw std::runtime_error("Webserv:  invalid listen directive (expected format: host:port)");
                else
                {
                    tmp.get_host(int_port[0], filename);
                    tmp.get_port(int_port[1], filename);
                }
            }
            else
                tmp.get_port(srv.host_port[i], filename);
            host_port.insert(tmp.host + ":" + tmp.port);
            servers.push_back(tmp);
        }
    }
}

void  Parser::parsing()
{
    for (size_t i = 0; i < lines.size(); i++)
    {
        std::vector<std::string> tmp;
        if (!lines[i].empty())
        {
            split_ws(tmp, lines[i]);
            for (size_t j = 0; j < tmp.size(); j++)
                tokens.push_back(tmp[j]);
        }
    }
    for (size_t i = 0; i < tokens.size(); i++)
    {
        if (tokens[i] != "server" && tokens[i] != "server{")
            throw std::runtime_error("Webserv : unknown directive " + tokens[i] + " in " + filename);
        else
            server_parse(i);
    }
    if (host_port.size() != servers.size())
        throw std::runtime_error("Webserv: two or more servers have the same host:port");
}

// Helper to format bytes nicely
std::string format_bytes(size_t bytes)
{
    std::ostringstream oss;
    
    if (bytes == 0)
        return "0";
    else if (bytes < 1024)
        oss << bytes << " bytes";
    else if (bytes < 1024 * 1024)
        oss << (bytes / 1024) << "K";
    else if (bytes < 1024 * 1024 * 1024)
        oss << (bytes / (1024 * 1024)) << "M";
    else
        oss << (bytes / (1024 * 1024 * 1024)) << "G";
    
    return oss.str();
}

// Print a single Location
void print_location_info(const Location& location)
{
    std::cout << "  Location: " << location.path << std::endl;
    
    // Print root
    std::cout << "    Root: " << (location.root.empty() ? "(none)" : location.root) << std::endl;
    
    // Print index files
    std:: cout << "    Index:  ";
    if (location.index.empty()) {
        std::cout << "(none)";
    } else {
        for (size_t i = 0; i < location.index.size(); i++)
        {
            std:: cout << location.index[i];
            if (i < location. index.size() - 1)
                std::cout << " | ";
        }
    }
    std::cout << std::endl;
    
    // Print redirect (return directive)
    std::cout << "    Return: ";
    if (location.reder.second.empty()) {
        std::cout << "(none)";
    } else {
        std::cout << location.reder.first << " " << location.reder. second;
    }
    std::cout << std::endl;
    
    // Print autoindex
    std::cout << "    Autoindex: " << (location. autoindex ? "on" : "off") << std::endl;
    
    // Print CGI
    std::cout << "    CGI: " << (location.cgi ? "on" : "off") << std::endl;
    
    // Print upload
    std::cout << "    Upload: " << (location.upload ? "on" : "off") << std::endl;
    
    // Print upload location
    if (location. upload) {
        std::cout << "    Upload Location: " << (location.upload_location.empty() ? "(none)" : location.upload_location) << std::endl;
    }
    
    // Print accepted methods
    std:: cout << "    Accepted Methods:  ";
    if (location.accpeted_methods.empty()) {
        std::cout << "(none)";
    } else {
        for (size_t i = 0; i < location.accpeted_methods.size(); i++)
        {
            std:: cout << location.accpeted_methods[i];
            if (i < location.accpeted_methods. size() - 1)
                std::cout << ", ";
        }
    }
    std:: cout << std::endl;
    std:: cout << "    Allowed type in cgi:  ";
    if (location.allowed_exe.empty()) {
        std::cout << "(none)";
    } else {
        for (size_t i = 0; i < location.allowed_exe.size(); i++)
        {
            std:: cout << location.allowed_exe[i];
            if (i < location.allowed_exe. size() - 1)
                std::cout << ", ";
        }
    }
    std:: cout << std::endl;
}

// Print a single Server
void print_server_info(const Server_data& server)
{
    std::cout << "Port:  " << server.port << std:: endl;
    std::cout << "Host: " << server. host << std::endl;
    
    // Print host: port combinations
    std::cout << "Host:Port Bindings:  ";
    if (server.host_port.empty()) {
        std::cout << "(none)";
    } else {
        for (size_t i = 0; i < server.host_port.size(); i++)
        {
            std:: cout << server.host_port[i];
            if (i < server.host_port.size() - 1)
                std:: cout << ", ";
        }
    }
    std::cout << std::endl;
    
    std::cout << "Client Max Body Size: " << format_bytes(server.cmbs) << std::endl;
    
    // Print CGI executable paths
    std::cout << "CGI Executables:" << std::endl;
    if (server.cgi_exe_path.empty()) {
        std::cout << "  (none)" << std::endl;
    } else {
        for (std::map<std::string, std::string>::const_iterator it = server.cgi_exe_path.begin();
             it != server.cgi_exe_path.end(); ++it)
        {
            std::cout << "  " << it->first << " -> " << it->second << std:: endl;
        }
    }
    
    // Print error pages
    std::cout << "Error Pages:" << std::endl;
    if (server.err_pages.empty()) {
        std::cout << "  (none)" << std::endl;
    } else {
        for (std::map<size_t, std::string>::const_iterator it = server. err_pages.begin();
             it != server.err_pages. end(); ++it)
        {
            if (it->second.find("<!DOCTYPE html>\n") == npos)
                std::cout << "  " << it->first << " -> " << it->second << std:: endl;
            else
                std::cout << "  " << it->first << " -> " << "default" << std:: endl;
        }
    }
    
    // Print locations
    std::cout << "Locations:" << std::endl;
    if (server.locations.empty()) {
        std::cout << "  (none)" << std::endl;
    } else {
        for (std::map<std:: string, Location>::const_iterator it = server.locations.begin();
             it != server.locations.end(); ++it)
        {
            print_location_info(it->second);
        }
    }
}

// Print all servers
void print_all_servers(const std::vector<Server_data>& servers)
{
    std::cout << "\n================ ALL SERVERS ================" << std::endl;
    std::cout << "Total servers: " << servers.size() << std::endl;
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
    print_all_servers(servers);
}
#include "Parser.hpp"

Location::Location() : autoindex(false), cgi(false), upload(false), login(false), is_index(false), is_autoindex(false), is_methods(false), is_root(false), is_return(false), is_cgi(false), is_upload(false), is_upload_location(false), is_allowed_exe(false), is_login(false), is_login_reder(false) {}

void Location::add_method(std::string method)
{
    if (method == "GET")
    {
        for (size_t i = 0; i < accpeted_methods.size();i++)
        {
            if (accpeted_methods[i] == "GET")
                throw std::runtime_error("Webserv: invalid allowed_methods directive :duplicated methods");
        }
        accpeted_methods.push_back("GET");
    }
    else if (method == "POST")
    {
        for (size_t i = 0; i < accpeted_methods.size();i++)
        {
            if (accpeted_methods[i] == "POST")
                throw std::runtime_error("Webserv: invalid allowed_methods directive :duplicated methods");
        }
        accpeted_methods.push_back("POST");
    }
    else if (method == "DELETE")
    {
        for (size_t i = 0; i < accpeted_methods.size();i++)
        {
            if (accpeted_methods[i] == "DELETE")
                throw std::runtime_error("Webserv: invalid allowed_methods directive :duplicated methods");
        }
        accpeted_methods.push_back("DELETE");
    }
}

void Location::add_path(std::string _path)
{
    if (_path[0] != '/' || _path.find("//") != npos 
        || _path.find("..") != npos || _path[0] == '.')
        throw std::runtime_error("Webserv: invalid path in location directive");
    if (*(_path.end() - 1) == '/' && _path != "/")
        _path.erase(_path.end() - 1);
    path = _path;
}
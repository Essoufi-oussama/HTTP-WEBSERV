#include "Parser.hpp"

Server_data::Server_data() : port("3000"), host("localhost"), cmbs(1024 * 1024), is_cmbs(false), is_listen(false), is_root(false)
{
    err_pages[400] = err_page(400, "Bad Request");
    err_pages[401] = err_page(401, "Unauthorized");
    err_pages[403] = err_page(403, "Forbidden");
    err_pages[404] = err_page(404, "Page Not Found");
    err_pages[405] = err_page(405, "Method Not Allowed");
    err_pages[408] = err_page(408, "Request Timeout");
    err_pages[413] = err_page(413, "Payload Too Large");
}

Server_data& Server_data::operator=(const Server_data& obj)
{
    root = obj.root;
    err_pages = obj.err_pages;
    locations = obj.locations;
    cmbs = obj.cmbs;
    is_cmbs = obj.is_cmbs;
    is_listen = obj.is_listen;
    is_root = obj.is_root;
    return *this;
}

std::string Server_data::err_page(size_t err_code, std::string message)
{
    std::ostringstream ss;
    ss << err_code;
    std::string code_str = ss.str();
    
    std::string html = "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "    <meta charset=\"UTF-8\">\n"
        "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
        "    <title>" + code_str + " - Error</title>\n"
        "    <style>\n"
        "        * {\n"
        "            margin: 0;\n"
        "            padding: 0;\n"
        "        }\n"
        "        body {\n"
        "            min-height:  100vh;\n"
        "            background-color: #222831;\n"
        "            display: flex;\n"
        "            justify-content: center;\n"
        "            align-items: center;\n"
        "            overflow: hidden;\n"
        "        }\n"
        "        .container {\n"
        "            text-align: center;\n"
        "        }\n"
        "        h1 {\n"
        "            font-family: 'Courier New', Courier, monospace;\n"
        "            font-size: 72px;\n"
        "            color: aliceblue;\n"
        "            margin: 10px 0;\n"
        "        }\n"
        "        .error-code {\n"
        "            font-size: 120px;\n"
        "        }\n"
        "    </style>\n"
        "</head>\n"
        "<body>\n"
        "    <div class=\"container\">\n"
        "        <h1 class=\"error-code\">" + code_str + "</h1>\n"
        "        <h1>" + message + "</h1>\n"
        "    </div>\n"
        "</body>\n"
        "</html>";
    
    return html;
}

void  Server_data::get_port(std::string _port, std::string filename)
{
    for (size_t i = 0; i < _port.size(); i++)
    {
        if (!isdigit(_port[i]))
            throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    }
    long t_p =  std::atol(_port.c_str());
    if (t_p < 0 || t_p > 65535)
        throw std::runtime_error("Webserv : invalid port in '" + _port + "' of the \"listen\" directive in " + filename);
    std::ostringstream ss;
    ss << t_p;
    port = ss.str();
}

static bool check_ip(long ip)
{
    return (ip < 0 || ip > 255);
}

bool check_digit(std::string str)
{
    for (size_t i = 0; i < str.size(); i++)
    {
        if (!isdigit(str[i]))
            return false;
    }
    return true;
}

static void check_host(std::string _host, std::string filename)
{
    const char specialChars[] = "!@#$%^&*()+=[]{}|\\:;\"'<>,?/";
    int count = 0;
    for (size_t i = 0; i < _host.size(); i++)
    {
        for (size_t j = 0; specialChars[j];j++)
        {
            if (_host[i] == specialChars[j])
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        }
        if (_host[i] == '.')
            count++;
    }
    if (count > 2 && count != 3)
        throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
}

void Server_data::get_host(std::string _host, std::string filename)
{
    check_host(_host, filename);
    if (_host.find(".") != npos)
    {
        if (*_host.begin() == '.' || *(_host.end() - 1) == '.')
            throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        std::vector<std::string> tmp;
        split(tmp, _host, ".");
        if (tmp.size() == 3 || tmp.size() == 2)
        {
            int only_d = 0;
            for (size_t i = 0; i < tmp.size(); i++)
            {
                if (!check_digit(tmp[i]))
                    only_d = 1;
            }
            if (!only_d)
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
            host = _host;
            return;
        }
        else if (tmp.size() > 4 || tmp.size() < 4)
            throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
        else
        {
            if (check_ip(std::atol(tmp[0].c_str())) || check_ip(std::atol(tmp[1].c_str())) ||check_ip(std::atol(tmp[2].c_str())) ||check_ip(std::atol(tmp[3].c_str())))
                throw std::runtime_error("Webserv:  invalid host in '" + _host + "' of the \"listen\" directive in " + filename);
            else
            {
                host = _host;
                return;
            }
        }
    }
    host = _host;
}

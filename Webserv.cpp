#include "Webserv.hpp"

str itostring(long long number)
{
	std::ostringstream ss;
    ss << number;
	return ss.str();
}

std::string http_status_text(int code)
{
    switch(code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 304: return "Not Modified";
        
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 408: return "Request Timeout";
        case 411: return "Length Required";
        case 413: return "Payload Too Large";
        case 414: return "URI Too Long";
        
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        case 504: return "Gateway Timeout";
        case 505: return "HTTP Version Not Supported";
        
        default: return "Unknown";
    }
}


str err_page(size_t err_code, std::string message)
{
    std::string code_str = itostring(err_code);
    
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

Webserv::Webserv(int ac, char **av) : data(ac, av){}
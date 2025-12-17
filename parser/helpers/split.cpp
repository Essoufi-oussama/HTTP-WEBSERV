#include "../Parser.hpp"

std::vector<std::string> split(std::string &content)
{
    std::vector<std::string> splited;
    size_t start = 0, pos;
    std::string tmp;

    pos = content.find(" ");
    if (pos == std::string::npos)
        splited.push_back(trim(content));
    while (pos != std::string::npos)
    {
        tmp = content.substr(start, (pos - start));
        tmp = trim(tmp);
        if (!tmp.empty() && tmp[0] != '#')
            splited.push_back(tmp);
        start = pos + 1;
        pos = content.find(" ", start);
    }
    tmp = content.substr(start);
    tmp = trim(tmp);
    if (!tmp.empty() && tmp[0] != '#')
        splited.push_back(tmp);
    return splited;
}
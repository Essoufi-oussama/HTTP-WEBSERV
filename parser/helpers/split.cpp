#include "../Parser.hpp"

void split(std::vector<std::string>& lines, std::string &content, std::string sep)
{
    size_t start = 0, pos;
    std::string tmp;
    lines.clear();

    pos = content.find(sep);
    if (pos == std::string::npos)
    {
        lines.push_back(content);
        return;
    }
    while (pos != std::string::npos)
    {
        tmp = content.substr(start, (pos - start));
        // tmp = trim(tmp);
        if (!tmp.empty())
            lines.push_back(tmp);
        start = pos + 1;
        pos = content.find(sep, start);
    }
    tmp = content.substr(start);
    // tmp = trim(tmp);
    if (!tmp.empty())
        lines.push_back(tmp);
}
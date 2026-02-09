#include "Parser.hpp"

void split(std::vector<std::string>& lines, std::string &content, std::string sep)
{
    size_t start = 0, pos;
    std::string tmp;

    pos = content.find(sep);
    if (pos == npos)
    {
        lines.push_back(content);
        return;
    }
    while (pos != npos)
    {
        tmp = content.substr(start, (pos - start));
        if (!tmp.empty())
            lines.push_back(tmp);
        start = pos + sep.size();
        pos = content.find(sep, start);
    }
    tmp = content.substr(start);
    if (!tmp.empty())
        lines.push_back(tmp);
}

void    split_ws(std::vector<std::string>& lines, std::string &content)
{
    size_t start = 0, i = 0;
    std::string tmp;

    while (i < content.size())
    {
        while ((i < content.size()) && isspace(content[i]))
            i++;
        start = i;
        while ((i < content.size()) && !isspace(content[i]))
            i++;
        tmp = content.substr(start, (i - start));
        if (!tmp.empty())
            lines.push_back(tmp);
        i++;
    }
}

void    classic_split(std::vector<std::string>& lines, std::string &content, std::string sep)
{
    size_t start = 0, i = 0;
    std::string tmp;

    while (i < content.size())
    {
        while ((i < content.size()) && sep.find(content[i]) != npos)
            i++;
        start = i;
        while ((i < content.size()) && sep.find(content[i]) == npos)
            i++;
        tmp = content.substr(start, (i - start));
        if (!tmp.empty())
            lines.push_back(tmp);
        i++;
    }
}

std::string trim(std::string& str)
{
	size_t	start;
	size_t	end;

	if (str.empty())
		return (str);
	end = str.size() - 1;
	start = 0;
	while (start < str.size() && isspace(str[start]))
		start++;
	while (end > 0 && isspace(str[end]))
		end--;
	return (str.substr(start, (end - start) + 1));
}
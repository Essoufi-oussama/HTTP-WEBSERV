#include "Parser.hpp"

void split(std::vector<std::string>& lines, std::string &content, std::string sep)
{
    size_t start = 0, pos;
    std::string tmp;

    pos = content.find(sep);
    if (pos == std::string::npos)
    {
        lines.push_back(content);
        return;
    }
    while (pos != std::string::npos)
    {
        tmp = content.substr(start, (pos - start));
        if (!tmp.empty())
            lines.push_back(tmp);
        start = pos + 1;
        pos = content.find(sep, start);
    }
    tmp = content.substr(start);
    if (!tmp.empty())
        lines.push_back(tmp);
}

void    split_ws(std::vector<std::string>& lines, std::string &content)
{
    size_t start = 0, i = 0;
    char flag;
    std::string tmp;

    while (i < content.size())
    {
        while ((i < content.size()) && isspace(content[i]))
            i++;
        while ((i < content.size()) && !isspace(content[i]))
        {
            if (content[i] == '\'' || content[i] == '\"')
            {
                flag = content[i];
                i++;
                while (i < content.size() && content[i] != flag)
                    i++;
                flag = 0;
            }
            i++;
        }
        tmp = content.substr(start, (i - start));
        if (!tmp.empty())
            lines.push_back(tmp);
        start = i + 1;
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

void check_quotes(std::string str)
{
    size_t count = 0;
    for (size_t i = 0; i < str.size(); i++)
    {
        if (str[i] == '\"')
            count++;
    }
    if (count % 2 != 0)
        throw std::runtime_error("Webserv: unexpected \'\"\'");
}

void remove_qoutes(std::string& str)
{
    size_t pos = str.find("\"");
    if (pos != std::string::npos)
    {
        str.erase(str.begin() + pos);
        pos = str.rfind("\"");
        if (pos != std::string::npos)
            str.erase(str.begin() + pos);
    }
    else
        return ;
}
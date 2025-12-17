#include "../Parser.hpp"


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
CC = c++
FLAGS = -Wall -Wextra -Werror -g -fsanitize=address #--std=c++98
Parser = parser/Parser.cpp parser/helpers.cpp parser/Server.cpp parser/Location.cpp
SRC =  ${Parser} main.cpp
OBJ = $(SRC:%.cpp=obj/%.o)
HEADERS = parser/Parser.hpp Webserv.hpp
NAME = Webserv

all: ${NAME}
	clear
	./Webserv config_exemple.conf

${NAME}: ${OBJ}
	${CC} ${FLAGS} $^ -o $@

obj/%.o: %.cpp ${HEADERS}
	@mkdir -p $(dir $@)
	${CC} ${FLAGS} -c $< -o $@

clean:
	rm -rf obj/

fclean: clean	
	rm -rf ${NAME}

re: fclean all

. PHONY: test test_invalid clean_tests fclean_tests all clean fclean re
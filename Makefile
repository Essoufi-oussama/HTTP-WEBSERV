CC = c++
FLAGS = -Wall -Wextra -Werror -g -fsanitize=address
Parser = parser/Parser.cpp parser/helpers/split.cpp parser/helpers/trim.cpp
SRC =  ${Parser} main.cpp
OBJ = ${SRC:.cpp=.o}
HEADERS = parser/Parser.hpp
NAME = Webserv

all: ${NAME}

${NAME}: ${OBJ}
	${CC} ${FLAGS} $^ -o $@

%.o: %.cpp ${HEADERS}
	${CC} ${FLAGS} -c $< -o $@

clean:
	rm -rf ${OBJ}

fclean: clean	
	rm -rf ${NAME}

re: fclean all

.PHONY: all clean fclean re 
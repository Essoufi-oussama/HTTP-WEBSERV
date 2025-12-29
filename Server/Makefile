CC = c++
FLAGS = -Wall -Wextra -Werror -g -fsanitize=address --std=c++98
SRC =  Parser.cpp Server.cpp 
OBJ = $(SRC:.cpp=.o)
HEADERS = Parser.hpp Server.hpp
NAME = Webserv

all: ${NAME}
	clear

${NAME}: ${OBJ}
	${CC} ${FLAGS} $(OBJ) -o $(NAME)

%.o: %.cpp ${HEADERS}
	${CC} ${FLAGS} -c $< -o $@

clean:
	rm -rf $(OBJ)

fclean: clean	
	rm -rf ${NAME}

re: fclean all

. PHONY: test test_invalid clean_tests fclean_tests all clean fclean re
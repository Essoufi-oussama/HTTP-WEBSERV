CC = c++
FLAGS = -Wall -Wextra -Werror #-g -fsanitize=address #--std=c++98
Parser = parser/Parser.cpp parser/helpers.cpp parser/Server.cpp parser/Location.cpp
Server = Server/read_events.cpp Server/Server.cpp Server/Parsing/RequestParser.cpp Server/Parsing/upload.cpp Server/Response.cpp Server/cgi.cpp Server/Session.cpp
SRC =  ${Parser} main.cpp ${Server} 
OBJ = $(SRC:%.cpp=obj/%.o)
HEADERS = parser/Parser.hpp Webserv.hpp Server/Parsing/Parser.hpp Server/Server.hpp
NAME = Webserv

all: ${NAME}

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
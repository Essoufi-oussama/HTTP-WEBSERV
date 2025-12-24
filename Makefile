CC = c++
FLAGS = -Wall -Wextra -Werror -g -fsanitize=address --std=c++98
Parser = parser/Parser.cpp parser/helpers/split.cpp parser/helpers/trim.cpp parser/Server.cpp parser/Location.cpp
SRC =  ${Parser} main.cpp
OBJ = $(SRC:%.cpp=obj/%.o)
HEADERS = parser/Parser.hpp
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

test: test_parser
	@echo "Running parser tests..."
	./tests/test_parser

test_parser:  tests/test_parser.cpp ${Parser}
	@mkdir -p tests
	${CC} ${FLAGS} $^ -o tests/test_parser

test_invalid:  test_invalid_configs
	@mkdir -p tests/configs
	@echo "Generating invalid config files..."
	./tests/test_invalid_configs

test_invalid_configs: tests/test_invalid_configs.cpp
	@mkdir -p tests
	${CC} ${FLAGS} $< -o tests/test_invalid_configs

clean_tests:
	rm -rf tests/test_parser tests/test_invalid_configs tests/configs test_temp.conf

fclean_tests:  clean_tests
	rm -rf tests/*. test

. PHONY: test test_invalid clean_tests fclean_tests all clean fclean re
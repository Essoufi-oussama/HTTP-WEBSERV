# Add these rules to your existing Makefile

test:  ${NAME} test_parser
	./test_parser

test_parser: tests/test_parser.cpp ${Parser}
	${CC} ${FLAGS} $^ -o $@

test_invalid:  ${NAME} test_invalid_configs
	@mkdir -p tests/configs
	./test_invalid_configs

test_invalid_configs: tests/test_invalid_configs.cpp
	${CC} ${FLAGS} $< -o $@

clean_tests:
	rm -rf test_parser test_invalid_configs tests/configs test_temp.conf

.PHONY:  test test_invalid clean_tests
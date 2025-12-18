#include <iostream>
#include <string>

// Individual test files for invalid configurations
// Run each one separately:  ./Webserv tests/configs/test_X.conf

struct TestCase {
    std::string name;
    std::string content;
    std::string expected_error;
};

void generate_test_files() {
    TestCase tests[] = {
        {
            "test_missing_semicolon. conf",
            "server\n{\n    listen 8080\n}",
            "unexpected end of line, expecting \";\""
        },
        {
            "test_extra_closing_brace.conf",
            "server\n{\n    listen 8080;\n}\n}",
            "unexpected \"}\""
        },
        {
            "test_missing_closing_brace.conf",
            "server\n{\n    listen 8080;\n",
            "unexpected end of file, expecting \"}\""
        },
        {
            "test_missing_opening_brace.conf",
            "server\n    listen 8080;\n}",
            "unexpected \"}\""
        },
        {
            "test_nested_missing_semicolon.conf",
            "server\n{\n    location\n    {\n        proxy_pass\n    }\n}",
            "unexpected end of line, expecting \";\""
        },
        {
            "test_mismatched_braces.conf",
            "server\n{\n    location\n    {\n        data;\n}\n}",
            "Mismatched braces"
        },
        {
            "test_statement_after_statement_no_semicolon.conf",
            "server\n{\n    listen 8080\n    root /var/www;\n}",
            "unexpected end of line, expecting \";\""
        }
    };

    for (const auto& test :  tests) {
        std::ofstream file("tests/configs/" + test.name);
        file << test.content;
        file.close();
        std::cout << "Created: " << test.name << std::endl;
        std::cout << "  Expected:  " << test.expected_error << std::endl;
        std:: cout << "  Run with: ./Webserv tests/configs/" << test.name << std::endl << std::endl;
    }
}

int main() {
    std::cout << "Generating invalid config test files..." << std::endl << std::endl;
    generate_test_files();
    return 0;
}
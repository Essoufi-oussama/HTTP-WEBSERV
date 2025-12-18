#include "../parser/Parser.hpp"
#include <fstream>
#include <iostream>
#include <cassert>
#include <cstdio>
#include <sys/wait.h>
#include <unistd.h>

// ANSI Color codes
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"

// Background colors
#define BG_RED     "\033[41m"
#define BG_GREEN   "\033[42m"

// Helper function to create temporary config files
void create_test_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    file << content;
    file.close();
}

// Helper function to cleanup test files
void cleanup_test_file(const std::string& filename) {
    std::remove(filename.c_str());
}

// Test function wrapper that expects the parser to NOT call exit()
bool test_valid_config(const std::string& test_name, const std::string& config) {
    std::cout << CYAN << "Testing: " << RESET << test_name << "...  ";
    std::string filename = "test_temp. conf";
    create_test_file(filename, config);
    
    // Fork to test since Parser calls exit() on error
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        // Redirect stderr and stdout to /dev/null to suppress output during testing
        freopen("/dev/null", "w", stderr);
        freopen("/dev/null", "w", stdout);
        
        char* argv[] = {(char*)"./Webserv", (char*)filename.c_str(), NULL};
        Parser p(2, argv);
        exit(0); // Should reach here if valid
    } else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
        cleanup_test_file(filename);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            std::cout << GREEN << BOLD << "✓ PASSED" << RESET << std:: endl;
            return true;
        } else {
            std:: cout << RED << BOLD << "✗ FAILED" << RESET << " " 
                      << YELLOW << "(parser rejected valid config)" << RESET << std::endl;
            return false;
        }
    }
    return false;
}

// Test function wrapper that expects the parser to call exit() with error
bool test_invalid_config(const std::string& test_name, const std::string& config) {
    std::cout << CYAN << "Testing: " << RESET << test_name << "...  ";
    std::string filename = "test_temp.conf";
    create_test_file(filename, config);
    
    // Fork to test since Parser calls exit() on error
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        // Redirect stderr and stdout to /dev/null to suppress error messages during testing
        freopen("/dev/null", "w", stderr);
        freopen("/dev/null", "w", stdout);
        
        char* argv[] = {(char*)"./Webserv", (char*)filename.c_str(), NULL};
        Parser p(2, argv);
        exit(0); // Should NOT reach here if invalid
    } else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
        cleanup_test_file(filename);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            std:: cout << GREEN << BOLD << "✓ PASSED" << RESET << " " 
                      << MAGENTA << "(correctly rejected)" << RESET << std::endl;
            return true;
        } else {
            std::cout << RED << BOLD << "✗ FAILED" << RESET << " " 
                      << YELLOW << "(parser accepted invalid config)" << RESET << std::endl;
            return false;
        }
    }
    return false;
}

int main() {
    std::cout << "\n" << BOLD << CYAN << "╔════════════════════════════════════╗" << RESET << std:: endl;
    std::cout << BOLD << CYAN << "║   CONFIG PARSER TEST SUITE        ║" << RESET << std::endl;
    std::cout << BOLD << CYAN << "╚════════════════════════════════════╝" << RESET << "\n" << std::endl;
    
    int passed = 0;
    int total = 0;
    
    // ==================== VALID CONFIGURATIONS ====================
    std::cout << BOLD << GREEN << "┌─────────────────────────────────────┐" << RESET << std:: endl;
    std::cout << BOLD << GREEN << "│  VALID CONFIGURATIONS               │" << RESET << std:: endl;
    std::cout << BOLD << GREEN << "└─────────────────────────────────────┘" << RESET << std::endl;
    
    // Test 1: Basic valid config
    total++; passed += test_valid_config("Basic valid config", 
R"(default_type
{
    adasdasd;
})");

    // Test 2: Nested blocks (from your example)
    total++; passed += test_valid_config("Nested blocks with comments", 
R"(default_type
{
    #asdasdasd ada da
    #s d sdsad asd as d
    adasdasd;
    http_x_forwarded_for
    {
        sadsad;
        http_x_forwarded_for
        {
            dfd;
        }
    }
})");

    // Test 3: Empty block
    total++; passed += test_valid_config("Empty block", 
R"(server
{
})");

    // Test 4: Multiple statements
    total++; passed += test_valid_config("Multiple statements", 
R"(server
{
    listen 8080;
    server_name localhost;
    root /var/www;
})");

    // Test 5: Only comments
    total++; passed += test_valid_config("Only comments", 
R"(# This is a comment
# Another comment
#Third comment)");

    // Test 6: Comments with special characters
    total++; passed += test_valid_config("Comments with braces and semicolons", 
R"(server
{
    # This comment has { and } and ;
    # Another { comment ;
    listen 8080;
})");

    // Test 7: Empty lines
    total++; passed += test_valid_config("Empty lines", 
R"(
server
{

    listen 8080;

}
)");

    // Test 8: Deeply nested blocks
    total++; passed += test_valid_config("Deeply nested blocks", 
R"(level1
{
    level2
    {
        level3
        {
            level4
            {
                data;
            }
        }
    }
})");

    // Test 9: Multiple top-level blocks
    total++; passed += test_valid_config("Multiple top-level blocks", 
R"(server
{
    listen 8080;
}
server
{
    listen 8081;
})");

    // Test 10: Whitespace variations
    total++; passed += test_valid_config("Whitespace variations", 
R"(  server  
{
		listen		8080;
    	root	/var/www	;
})");

    // Test 11: Block name with underscores and numbers
    total++; passed += test_valid_config("Block name with underscores and numbers", 
R"(server_1
{
    location_2
    {
        proxy_pass;
    }
})");

    // Test 12: Opening brace on same line
    total++; passed += test_valid_config("Opening brace on same line", 
R"(server {
    listen 8080;
})");

    // Test 13: Statement and closing brace
    total++; passed += test_valid_config("Statement and closing brace", 
R"(server
{
    listen 8080; })");

    // Test 14: Multiple nested blocks
    total++; passed += test_valid_config("Multiple nested blocks", 
R"(server
{
    location1
    {
        data1;
    }
    location2
    {
        data2;
    }
})");

    // Test 15: Mixed tabs and spaces
    total++; passed += test_valid_config("Mixed tabs and spaces", 
R"(server
{
	listen	8080;
    root    /var/www;
		index	index.html;
})");

    // Test 16: Empty file
    total++; passed += test_valid_config("Empty file", "");

    // Test 17: Only whitespace
    total++; passed += test_valid_config("Only whitespace", 
R"(
    
        
)");

    std::cout << std::endl;
    
    // ==================== INVALID CONFIGURATIONS ====================
    std::cout << BOLD << RED << "┌─────────────────────────────────────┐" << RESET << std::endl;
    std::cout << BOLD << RED << "│  INVALID CONFIGURATIONS             │" << RESET << std:: endl;
    std::cout << BOLD << RED << "└─────────────────────────────────────┘" << RESET << std::endl;
    
    // Test 18: Missing semicolon
    total++; passed += test_invalid_config("Missing semicolon", 
R"(server
{
    listen 8080
})");

    // Test 19: Extra closing brace
    total++; passed += test_invalid_config("Extra closing brace", 
R"(server
{
    listen 8080;
}
})");

    // Test 20: Missing closing brace
    total++; passed += test_invalid_config("Missing closing brace", 
R"(server
{
    listen 8080;
)");

    // Test 21: Missing opening brace
    total++; passed += test_invalid_config("Missing opening brace", 
R"(server
    listen 8080;
})");

    // Test 22: Missing semicolon in nested block
    total++; passed += test_invalid_config("Missing semicolon in nested block", 
R"(server
{
    location
    {
        proxy_pass
    }
})");

    // Test 23: Extra opening brace
    total++; passed += test_invalid_config("Extra opening brace", 
R"(server
{
    {
    listen 8080;
})");

    // Test 24: Statement without semicolon before next statement
    total++; passed += test_invalid_config("No semicolon between statements", 
R"(server
{
    listen 8080
    root /var/www;
})");

    // Test 25: Only opening braces
    total++; passed += test_invalid_config("Only opening braces", 
R"({
{
{)");

    // Test 26: Only closing braces
    total++; passed += test_invalid_config("Only closing braces", 
R"(}
}
})");

    // Test 27: Nested statement missing semicolon
    total++; passed += test_invalid_config("Nested statement missing semicolon", 
R"(server
{
    location
    {
        level3
        {
            data
        }
    }
})");

    // Test 29: Actually mismatched braces - unbalanced count
    total++; passed += test_invalid_config("Unbalanced braces - too many closing", 
R"(server
{
    location
    {
        data;
    }
}
}
}")");  // Extra closing brace

    // Test 29: Statement on line without semicolon followed by block
    total++; passed += test_invalid_config("Statement without semicolon before block", 
R"(server
{
    some_directive
    location
    {
        data;
    }
})");

    // Test 30: Multiple consecutive opening braces
    total++; passed += test_invalid_config("Multiple consecutive opening braces", 
R"(server {{
    listen 8080;
})");

    std::cout << "\n" << BOLD << CYAN << "═══════════════════════════════════════" << RESET << std::endl;
    std::cout << BOLD << WHITE << "   TEST SUITE COMPLETE" << RESET << std::endl;
    std::cout << BOLD << CYAN << "═══════════════════════════════════════" << RESET << std::endl;
    
    std::cout << BOLD << "Results: " << GREEN << passed << RESET << BOLD << "/" 
              << BLUE << total << RESET << BOLD << " tests passed" << RESET << std::endl;
    
    if (passed == total) {
        std::cout << BG_GREEN << BOLD << " ✓ ALL TESTS PASSED!  " << RESET << std::endl;
        return 0;
    } else {
        std::cout << BG_RED << BOLD << " ✗ " << (total - passed) << " TEST(S) FAILED " << RESET << std::endl;
        return 1;
    }
}
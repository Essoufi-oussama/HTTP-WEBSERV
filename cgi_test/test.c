#include <stdio.h>

int main()
{
    printf("Status: 200 OK\r\n");
    printf("Content-Type: text/html\r\n");
    printf("Content-Length: 18\r\n");
    printf("\r\n");
    printf("<h1>Hello CGI</h1>");
}
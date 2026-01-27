#!/bin/bash
# nph-hello.cgi

# NPH scripts must output the FULL HTTP response
# Including the status line! 

echo "HTTP/1.0 200 OK"
echo "Content-Type: text/html"
echo "Server: My-NPH-Script/1.0"
echo ""
echo "<html>"
echo "<head><title>NPH Hello</title></head>"
echo "<body>"
echo "<h1>Hello from NPH-CGI!</h1>"
echo "<p>This is a No Parsed Headers script.</p>"
echo "</body>"
echo "</html>"
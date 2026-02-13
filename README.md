# 42-HTTP-WEBSERV-CPP
![C++](https://img.shields.io/badge/C++-98-blue.svg)
![42 School](https://img.shields.io/badge/42-Project-000000.svg)

*This project was created as part of the 42 curriculum by [ihamani](https://github.com/nerovanity), [oessoufi](https://github.com/Essoufi-oussama), and [ayel-arr](https://github.com/aymane5554).*

## Description
A custom HTTP web server implemented from scratch in C++98.

**Overview:** `webserv` is a custom, non-blocking HTTP server utilizing `epoll` and TCP sockets for communication. It handles multiple client connections concurrently without threading, implements standard HTTP methods (GET, POST, DELETE), and supports CGI for executing dynamic scripts.

---

## Key Features
* **C++98 Compliant:** Written strictly according to the C++98 standard.
* **Non-Blocking I/O:** Utilizes `epoll` (Linux) to handle multiplexing and manage multiple clients efficiently on a single thread.
* **HTTP/1.1 Basics:** Supports GET, POST, and DELETE methods.
* **Dynamic Configuration:** Parses a custom `.conf` file to set up multiple virtual servers, ports, and route-specific behaviors.
* **CGI Support:** Capable of executing scripts (e.g., Python) and returning the dynamic output to the client.
* **Static File Serving:** Serves HTML, CSS, JavaScript, and image files.
* **Directory Listing:** Auto-generates index pages for directories if enabled.
* **File Uploads:** Securely handles multipart form data and file uploads.
* **Cookie & Session Management:** Successfully parses and sets `Cookie` and `Set-Cookie` headers, allowing the server to maintain user state, handle logins, and manage active sessions across multiple requests.
* **Multiple CGI Extension Support:** Dynamically routes different file extensions (e.g., `.php`, `.py`, `.sh`) to their respective interpreters based on the configuration rules, rather than being hardcoded to a single language.

---

## Architecture

At its core, `webserv` operates on an event loop driven by `epoll`. 



1. **Initialization:** The server parses the config file, creates non-blocking listening sockets for each specified port, and adds them to the `epoll` instance.
2. **Event Loop:** The server waits for events. If a listening socket is ready, it accepts the new client connection.
3. **Request Parsing:** If a client socket is ready for reading, the server reads the raw HTTP request, parses the headers, and determines the target route.
4. **Processing & CGI:** Depending on the route rules, the server fetches a static file, accepts an upload, or forks a process to execute a CGI script via pipes.
5. **Response:** The server constructs the HTTP response headers and body, then writes it back to the client socket when it is ready for writing.

---

## Project Structure

```text
.
├── cgi-bin/              # Testing scripts for CGI implementation
│   ├── 1g_test.sh
│   ├── echo.php
│   ├── env.py
│   ├── nph_simple.sh
│   ├── test.php
│   └── ...
├── parser/               # Configuration file parsing logic
│   ├── helpers.cpp
│   ├── Location.cpp
│   ├── Parser.cpp
│   ├── Parser.hpp
│   └── Server.cpp        # Server block configuration data
├── Server/               # Core HTTP server and request handling
│   ├── Parsing/          # HTTP request parsing
│   ├── cgi.cpp           # CGI execution and pipe management
│   ├── Post.cpp          # POST method handling and file uploads
│   ├── read_events.cpp   # epoll event loop reading
│   ├── Response.cpp      # HTTP response construction
│   ├── Server.cpp        # Server logic and socket setup
│   ├── Server.hpp
│   └── Session.cpp       # Session & Cookie management (Bonus)
├── main.cpp              # Entry point
├── Makefile              # Compilation rules
├── README.md             
├── session.conf          # Example configuration file
├── Webserv.cpp           # Main webserv manager
└── Webserv.hpp
```

---

## Instructions

### Prerequisites
Ensure you have the following installed on your system:
- `make`
- `c++`

### Compilation
Clone the repository and build the executable using the provided Makefile:
```bash
git clone https://github.com/nerovanity/42-HTTP-WEBSERV-CPP.git
cd 42-HTTP-WEBSERV-CPP
make
```

### Execution
Run the server by providing a configuration file. If no file is provided, a default may be used (depending on implementation):
```bash
./webserv example.conf
```

---

## Configuration Guide
The server's behavior is entirely defined by the configuration file. It allows you to set up multiple server blocks (`server { ... }`), each listening on specific ports and hosts.

### Example Syntax:
```nginx
server {
    listen 127.0.0.1:8080;
    error_page 404 /errors/404.html;
    client_max_body_size 2M;

    location / 
    {
        root /var/www/html;
        allowed_methods GET POST;
        autoindex on;
    }

    location /cgi-bin
    {
        root /var/www/cgi-bin;
        cgi on;
        allowed_exe .php .py;
    }

    location /upload
    {
        root /var/www/upload;
        upload on;
        allowed_methods GET POST DELETE;
    }
}
```

**Global & Server Settings:**
* `error_page`: Set default error pages (e.g., `error_page 500 500e.html;`).
* `client_max_body_size`: Limit the client body size (e.g., `client_max_body_size 1k;`).
* `login_route`: Define the login route for session usage.
* `login_reder`: Define the login redirection path.

**Routing Rules (`location /route { ... }`):**
* `root`: The root directory for the route (e.g., `root /var/www;`).
* `cgi`: Enable or disable CGI (`on` | `off`).
* `allowed_exe`: Allowed CGI extensions (e.g., `allowed_exe .py .sh .php;`).
* `autoindex`: Enable or disable directory listing (`on` | `off`).
* `index`: Default file(s) to serve when a directory is requested.
* `upload`: Authorize client file uploads (`on` | `off`).
* `upload_location`: Storage location for uploaded files.
* `return`: HTTP redirection (e.g., `return 301 /new-path;`).
* `allowed_methods`: Accepted HTTP methods for the route (e.g., `allowed_methods GET POST DELETE;`).
* `login`: Protect the route with a login requirement (`on` | `off`).

---

## Testing

Once the server is running, you can test it using a web browser (e.g., `http://localhost:8080`) or via the command line using `curl`:

**Test a GET Request:**
```bash
curl -v http://localhost:8080/
```

**Test a POST Request (Upload):**
```bash
    curl -v -X POST -F "file=@/path/to/your/testfile.txt" http://localhost:8080/upload-endpoint
```

**Stress Testing:**
During evaluation, it is common to use tools like `siege` to test the server's availability and memory management under load:
```bash
siege -b -c 50 -t 1M http://localhost:8080/
```

---

## Resources

* [RFC 1945 - HTTP/1.0](https://datatracker.ietf.org/doc/html/rfc1945)
* [RFC 3875 - CGI Version 1.1](https://datatracker.ietf.org/doc/html/rfc3875)
* [UNIX Network Programming, Volume 1, Third Edition](https://github.com/ben-elbert/books/blob/master/UNIX%20Network%20Programming%2C%20Volume%201%2C%20Third%20Edition%2C%20The%20Sockets%20Networking%20API.pdf)

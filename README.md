*This project has been created as part of the 42 curriculum by ihamani, oessoufi, ayel-arr.*

# Webserv

## Description
    A custom HTTP webserver implemented in cpp 98.

**Overview:** webserv is an custom HTTP non blocking server using `epoll` and using TCP socket for  communecation, implementing (GET, POST, DELETE) requests and CGI for executing scriptes based on extension.

## Instructions

### Prerequisites

Ensure you have the following installed:
- `cmake`
- A C++ compiler `c++`

### Compilation

Clone the repository and build the executable using the provided Makefile:
```bash
cd webserv
make
```

### Execution

```bash
 ./webserv exemple.conf
 ```

### Configuration
The servers behavior is defined by the configuration file. It allows you to set up multiple servers, each one listening on a specific ports and hosts

you can also configure:
<ul>
  <li>Default error pages <code>error_page 500 500e.html;</code></li>
  <li>Client body size limits <code>client_max_body_size 1k;</code></li>
  <li>Login route in case of session usage<code>login_route /login;</code></li>
  <li>Login rederection in case of session usage <code>login_route /login;</code></li>
  <li>Routing rules <code>location /route</code></li>
</ul>

For Routing rules you can configure:
<ul>
  <li>The Root of your router <code>root /[path];</code></li>
  <li>CGI availability <code>cgi [on | off];</code></li>
  <li>Allowed CGI exetensions <code>allowd_exe [.py, .sh, .php];</code></li>
  <li>Enabling or disabling directory listing <code>autoindex [on | off];</code></li>
  <li>Default file to serve when the requested resource is a directory <code>index file1.html file2.php ...;</code></li>
  <li>Uploading files from the clients to the server is authorized or not <code>upload [on | off];</code></li>
  <li>Upload storage location <code>upload_location /[path];</code></li>
  <li>HTTP redirection <code>return 301 | 302 [path];</code></li>
  <li>List of accepted HTTP methods for the route <code>allowed_methods [GET, POST, DELETE];</code></li>
  <li>Login protected <code>login [on |off];</code></li>
</ul>


## Resources

### References

[RFC 1945](https://datatracker.ietf.org/doc/html/rfc1945)

[RFC 3875](https://datatracker.ietf.org/doc/html/rfc3875)

[UNIX Network Programming, Volume 1, Third Edition, The Sockets Networking API.pdf](https://github.com/ben-elbert/books/blob/master/UNIX%20Network%20Programming%2C%20Volume%201%2C%20Third%20Edition%2C%20The%20Sockets%20Networking%20API.pdf)

### AI Usage
***Documentation & formatting:*** Used to structure, format, and polish the grammar of this README.md file.
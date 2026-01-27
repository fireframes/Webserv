# Webserv

*This project has been created as part of the 42 curriculum by jichompo, mmaksimo, yrouzaud.*

## Description

**Webserv** is a from-scratch HTTP/1.1 web server written in C++98, built to understand how web servers like NGINX or Apache work under the hood. The user can run this server on the local machine to host websites, handle file uploads, and execute dynamic scripts—all without relying on external libraries. The implementation focuses on efficient event-driven architecture using epoll to handle hundreds of connections simultaneously without creating threads or blocking operations.

### Goal

The primary objective is to build a production-capable web server from the ground up with the following features:

- **Serving static websites** — Host HTML/CSS/JS files and images, just like visiting any regular website in a browser
- **Handling multiple simultaneous connections** — Serve many users at once using non-blocking I/O and epoll, similar to how real web servers scale
- **Processing GET, POST, and DELETE requests** — Support browsing pages (GET), submitting forms/uploading files (POST), and removing resources (DELETE)
- **Executing CGI scripts** — Run PHP or Python scripts dynamically to generate web pages on-the-fly, enabling interactive web applications
- **Managing file uploads** — Accept and store files sent from web forms using multipart encoding
- **Supporting multiple virtual hosts** — Run different websites on different ports or domain names from a single server instance

### Overview

The server uses a configuration file (inspired by NGINX syntax) to define server blocks, location routing, CGI handling, and various HTTP settings. It employs epoll-based event-driven architecture to efficiently handle multiple connections simultaneously without blocking. The implementation includes comprehensive HTTP request parsing, response generation with appropriate status codes, and error handling to ensure the server remains stable under various conditions.

## Instructions

### Compilation

```bash
make
```

This creates the `webserv` executable in the project root directory.

### Running the Server

```bash
./webserv [configuration_file]
```

If no configuration file is provided, the server uses `siege_with_locations.conf` by default.

**Example:**
```bash
./webserv siege_with_locations.conf
```

The example configuration file sets up three servers:
- Port 8002: Test server with CGI support at `/cgi`
- Port 8080: Main server with file uploads at `/uploads`
- Port 4243: Simple static file server

### Testing

Open a browser and navigate to:
```
http://localhost:8080/
http://localhost:8002/static/
```

Or use curl:
```bash
curl http://localhost:8080/
```

### Cleanup

```bash
make clean   # Remove object files
make fclean  # Remove object files and executable
make re      # Rebuild from scratch
```

## Resources

**epoll()**
https://suchprogramming.com/epoll-in-3-easy-steps/

**HTTP server**
https://medium.com/from-the-scratch/http-server-what-do-you-need-to-know-to-build-a-simple-http-server-from-scratch-d1ef8945e4fa

**TCP socket programming**
https://w3.cs.jmu.edu/kirkpams/OpenCSF/Books/csf/html/TCPSockets.html

### Configuration File Parsing

**Classic References:**

- **NGINX Configuration Documentation** — [nginx.org/en/docs](https://nginx.org/en/docs/) for syntax inspiration and server/location block semantics

**AI Usage in Configuration Parsing:**

AI tools were used for the following tasks in the configuration parsing subsystem:

1. **Architecture Design** — Discussing two-phase parsing approach and evaluating alternatives
2. **Error Handling Strategy** — Designing ConfigError exception class with line number tracking
3. **Token Grammar Definition** — Refining token types and recognition patterns
4. **Edge Case Identification** — Generating test cases for string escaping, nested blocks, and malformed input
5. **Validation Logic** — Implementing type checking and boundary validation methods
6. **Code Review** — Identifying potential bugs in parser edge cases

The core recursive descent parser structure (parseServerBlock, parseLocationBlock, directive parsing), tokenizer state machine logic, and integration with ServerConfig/Location data structures were implemented manually with AI serving as a technical reference and debugging assistant.

## Configuration File Parsing

### Supported Directives

**Server-level directives:**
- `listen` — Port number (1-65535)
- `host` — IP address or hostname
- `server_name` — Virtual host identifier
- `root` — Document root directory
- `index` — Default file for directory requests
- `client_max_body_size` — Maximum request body size in bytes
- `error_page` — Custom error pages (e.g., `error_page 404 /404.html`)

**Location-level directives:**
- `root` / `alias` — Directory mapping for the route
- `index` — Default files for this location
- `autoindex` — Directory listing (on/off)
- `allowed_methods` — HTTP methods (GET, POST, DELETE)
- `deny all` — Forbid all access
- `return` — HTTP redirect path
- `client_max_body_size` — Override server-level limit
- `upload_enable` / `upload_store` — File upload configuration
- `cgi_extension` / `cgi_path` — CGI script handling

### Configuration Example

```nginx
server {
    listen 8080;
    host 127.0.0.1;
    server_name example.com;
    root www;
    index index.html;
    client_max_body_size 5000000;
    error_page 404 /errors/404.html;
    
    location / {
        allowed_methods GET POST;
        autoindex off;
    }
    
    location /cgi-bin {
        cgi_extension .php .py;
        cgi_path /usr/bin/php-cgi /usr/bin/python3;
    }
    
    location /uploads {
        allowed_methods POST DELETE;
        upload_enable on;
        upload_store /var/uploads;
    }
}
```

### Technical Design Choices

**Two-Phase Parsing Architecture:**
- Phase 1 (Tokenization): Convert raw text into labeled tokens (IDENTIFIER, STRING, NUMBER, braces, semicolons)
- Phase 2 (Recursive Descent): Build data structures by traversing token stream with grammar rules

This separation simplifies error handling and makes the parser easier to debug and extend compared to single-pass parsing.

**Manual Tokenizer:**
Due to C++98 constraints and the need for precise error reporting, the tokenizer was implemented manually rather than using lexer generators. This provides full control over line number tracking and custom error messages.

**Fail-Fast Error Philosophy:**
Configuration errors stop parsing immediately with line numbers and context. Invalid configurations prevent server startup rather than running with potentially dangerous defaults.

**Data Structure Design:**
Configuration is parsed into hierarchical C++ objects (`Config` → `ServerConfig` → `Location`) with validation during construction. This ensures type safety and encapsulation, with runtime queries optimized for request handling.

**Managing all the servers:**
Create a server manager by using epoll() to create a verticle scalable server without running out the available resources. 

**How select() VS epoll() works:**
Originally, select() is used to manage all the server. How select() works is by actively loop through all the socket fd one by one, and check if there is any update from each server. Imagine a classroom of 10 people : at the end of the class, the teacher walks around to each student desk and ask the student personally if they have any questions. With a small classroom, this seems possible. Now imagine if the classroom is filled with 1000 students, now the workload will pile up on the teacher. 

epoll(), on the other hand, does not loop through all the sockets, but if each socket fd is ready for any updates, it puts itself on the list, and the epoll() will check the list periodically. The teacher does not walk one by one to each students anymore, but rather have each student raise their hand instead. 

```
	int epoll_fd = epoll_create1(0); // initiate the epoll()

	struct epoll_event ev; // create a epoll_event for each fd
	ft_memset(&ev, 0, sizeof(ev)); // reset all data
	ev.events = EPOLLIN; // assign to watch only for input event
	ev.data.fd = fd; // assign the fd
	if (epoll_ctl(epollFD_, EPOLL_CTL_ADD, fd, &ev) == -1) // EPOLL_CTL_ADD to add this into the watching list.  
		throw std::runtime_error("epoll_ctl ADD listen fd failed");
```
